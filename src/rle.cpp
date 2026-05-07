#include <vector>
#include <iostream>
#include <fstream>
#include "rle.h"

namespace rle {

    namespace { //внутренние служебные функции и константы
        
        constexpr byte MAX_RUN_LENGTH = 255; // Для повторяющихся серий
        constexpr int8_t MAX_LITERAL = 127;// Для одиночных серий (по модулю)

        //запись в файл для обычного RLE (символ, число повторов)
        void write_pair(std::ofstream& out, byte b, byte len) {
            out.write(reinterpret_cast<const char*>(&b), 1);
            out.write(reinterpret_cast<const char*>(&len), 1);
        }        

        // проверка длинны серии для улучшенного RLE
        constexpr bool should_use_run(size_t run_len) noexcept {
            return run_len >= 3;  // 1 или 2 повтора невыгодно
        }
    }
    //------------------- сжатие / распаковка массивов -------------//

    //простой RLE - сжатие
    std::vector<byte> compress(const std::vector<byte>& input) {
        std::vector<byte> output;
        if (input.empty()) return output;

        for (size_t i = 0; i < input.size();) {
            byte current = input[i];
            size_t run = 1;

            while (i + run < input.size() &&
                input[i + run] == current &&
                run < MAX_RUN_LENGTH) {
                ++run;
            }

            output.push_back(current);
            output.push_back(static_cast<byte>(run));
            i += run;
        }

        return output;
    }

    //простой RLE - распаковка
    std::vector<byte> decompress(const std::vector<byte>& input) {
        std::vector<byte> output;

        for (size_t i = 0; i + 1 < input.size(); i += 2) {
            byte value = input[i];
            byte count = input[i + 1];
            output.insert(output.end(), count, value);
        }

        return output;
    }

    //улучшенный RLE - сжатие
    std::vector<byte> compress_improved(const std::vector<byte>& input) {
        std::vector<byte> output;
        if (input.empty()) return output;

        size_t i = 0;
        const size_t n = input.size();

        while (i < n) {
            // 1. Пытаемся найти серию повторов
            size_t run_start = i;
            while (i + 1 < n &&
                input[i] == input[i + 1] &&
                (i - run_start + 1) < MAX_LITERAL) {
                ++i;
            }
            size_t run_len = i - run_start + 1;

            if (should_use_run(run_len)) {
                // Кодируем как RUN: [+длина, байт]
                output.push_back(static_cast<byte>(run_len));  // положительный маркер
                output.push_back(input[run_start]);
                ++i;  // переходим дальше
                continue;
            }

            // 2. Иначе кодируем как LITERAL (блок одиночных символов)
            i = run_start;  // откатываем
            size_t lit_start = i;

            // Собираем literal, пока выгодно
            while (i < n) {
                // Смотрим, не начинается ли здесь длинная серия повторов
                size_t next_run_start = i;
                while (next_run_start + 1 < n &&
                    input[next_run_start] == input[next_run_start + 1] &&
                    (next_run_start - i + 1) < MAX_LITERAL) {
                    ++next_run_start;
                }
                size_t run_len_here = next_run_start - i + 1;

                // Если нашли хорошую серию (>=3) и она не в самом начале literal
                if (should_use_run(run_len_here) && lit_start != i) {
                    break;  // заканчиваем literal
                }

                // Добавляем текущий символ в literal
                ++i;
                if (i - lit_start >= MAX_LITERAL) break;
            }

            size_t lit_len = i - lit_start;
            // Кодируем как LITERAL: [-длина, байт1, байт2, ...]
            output.push_back(static_cast<byte>(-static_cast<int8_t>(lit_len)));
            for (size_t j = lit_start; j < i; ++j) {
                output.push_back(input[j]);
            }
        }

        return output;
    }

    //улучшенный RLE - распаковка
    std::vector<byte> decompress_improved(const std::vector<byte>& input) {
        std::vector<byte> output;
        size_t i = 0;
        const size_t n = input.size();

        while (i < n) {
            int8_t marker = static_cast<int8_t>(input[i]);
            ++i;

            if (marker > 0) {
                // RUN: marker = длина повтора
                if (i >= n) break;  // защита от повреждённых данных
                byte value = input[i];
                ++i;

                for (int8_t j = 0; j < marker; ++j) {
                    output.push_back(value);
                }
            }
            else {
                // LITERAL: |marker| = количество байт
                int8_t count = -marker;  // превращаем -3 в 3
                for (int8_t j = 0; j < count; ++j) {
                    if (i >= n) break;  // защита от повреждённых данных
                    output.push_back(input[i]);
                    ++i;
                }
            }
        }

        return output;
    }

    //------------------- сжатие / распаковка файлов -------------//

    //простой RLE - сжатие
    bool compress_file(const std::string& input_path,
        const std::string& output_path,
        size_t buffer_size) {
        std::ifstream input(input_path, std::ios::binary);
        std::ofstream output(output_path, std::ios::binary);

        if (!input || !output) {
            std::cerr << "Error: Cannot open files" << std::endl;
            return false;
        }

        struct State { //служебная структура для текущего статуса чтения данных
            byte current_byte = 0;
            byte current_count = 0;
        } state;

        std::vector<byte> buffer(buffer_size); //буфер для чтения данных

        while (input) {
            input.read(reinterpret_cast<char*>(buffer.data()), buffer.size()); //считываем кусок
            size_t bytes_read = input.gcount();

            for (size_t i = 0; i < bytes_read; ++i) { //а теперь считаем символы
                byte b = buffer[i];

                if (state.current_count == 0) { //если статус был пустой, инициализируем его считанным символом
                    state.current_byte = b;
                    state.current_count = 1;
                }
                else if (b == state.current_byte && state.current_count < MAX_RUN_LENGTH) { //проверяем символ и run
                    ++state.current_count; //и увеличиваем счетчик
                } 
                else { //или записываем предыдущий статус и инициализируем статус заново
                    write_pair(output, state.current_byte, state.current_count);
                    state.current_byte = b;
                    state.current_count = 1;
                }
            }
        }

        if (state.current_count > 0) { //если в статусе что-то осталось, то записываем его
            write_pair(output, state.current_byte, state.current_count);
        }

        return true;
    }
    
    //простой RLE - распаковка
    bool decompress_file(const std::string& input_path,
        const std::string& output_path) {
        std::ifstream input(input_path, std::ios::binary);
        std::ofstream output(output_path, std::ios::binary);

        if (!input || !output) {
            std::cerr << "Error: Cannot open files" << std::endl;
            return false;
        }

        while (input) { //считываем весь файл "парами" 
            char byte_ch, count_ch;
            input.get(byte_ch);
            if (!input) break;

            input.get(count_ch);
            if (!input) {
                std::cerr << "Error: Corrupted RLE file" << std::endl;
                return false;
            }

            byte b = static_cast<byte>(byte_ch);
            byte count = static_cast<byte>(count_ch);

            for (byte i = 0; i < count; ++i) { //и записываем символ в новый файл
                output.put(static_cast<char>(b));
            }
        }

        return true;
    }

    //улучшенный RLE - сжатие
    bool compress_file_improved(const std::string& input_path,
        const std::string& output_path) {
        // Открываем входной файл в бинарном режиме
        std::ifstream input(input_path, std::ios::binary);
        if (!input) {
            std::cerr << "Error: Cannot open input file: " << input_path << std::endl;
            return false;
        }

        // Определяем размер файла
        input.seekg(0, std::ios::end);
        size_t file_size = input.tellg();
        input.seekg(0, std::ios::beg);

        // Читаем весь файл в память
        std::vector<byte> data(file_size);
        input.read(reinterpret_cast<char*>(data.data()), file_size);

        if (!input) {
            std::cerr << "Error: Cannot read input file" << std::endl;
            return false;
        }
        input.close();

        // Сжимаем улучшенным алгоритмом
        std::cout << "Compressing " << file_size << " bytes..." << std::endl;
        std::vector<byte> compressed = compress_improved(data);

        // Записываем сжатые данные
        std::ofstream output(output_path, std::ios::binary);
        if (!output) {
            std::cerr << "Error: Cannot create output file: " << output_path << std::endl;
            return false;
        }

        output.write(reinterpret_cast<const char*>(compressed.data()), compressed.size());
        output.close();        

        return true;
    }

    //улучшенный RLE - распаковка
    bool decompress_file_improved(const std::string& input_path,
        const std::string& output_path) {
        // Открываем сжатый файл
        std::ifstream input(input_path, std::ios::binary);
        if (!input) {
            std::cerr << "Error: Cannot open input file: " << input_path << std::endl;
            return false;
        }

        // Определяем размер
        input.seekg(0, std::ios::end);
        size_t compressed_size = input.tellg();
        input.seekg(0, std::ios::beg);

        // Читаем сжатые данные
        std::vector<byte> compressed(compressed_size);
        input.read(reinterpret_cast<char*>(compressed.data()), compressed_size);

        if (!input) {
            std::cerr << "Error: Cannot read compressed file" << std::endl;
            return false;
        }
        input.close();

        // Распаковываем
        std::cout << "Decompressing " << compressed_size << " bytes..." << std::endl;
        std::vector<byte> decompressed = decompress_improved(compressed);

        // Записываем результат
        std::ofstream output(output_path, std::ios::binary);
        if (!output) {
            std::cerr << "Error: Cannot create output file: " << output_path << std::endl;
            return false;
        }

        output.write(reinterpret_cast<const char*>(decompressed.data()), decompressed.size());
        output.close();        

        return true;
    }
} //namespace rle