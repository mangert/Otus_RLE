// tests/test_runner.cpp
#include "../headers/rle.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <cassert>
#include <chrono>

using namespace rle;

// ========== Утилиты ==========
void print_bytes(const std::vector<byte>& data, const std::string& name) {
    std::cout << name << " (" << data.size() << " bytes): ";
    for (size_t i = 0; i < std::min(data.size(), size_t(50)); ++i) {
        if (data[i] >= 32 && data[i] <= 126)
            std::cout << static_cast<char>(data[i]);
        else
            std::cout << '[' << (int)data[i] << ']';
    }
    if (data.size() > 50) std::cout << "...";
    std::cout << std::endl;
}

void print_bytes_hex(const std::vector<byte>& data, const std::string& name) {
    std::cout << name << " (" << data.size() << " bytes): ";
    for (size_t i = 0; i < std::min(data.size(), size_t(50)); ++i) {
        printf("%02X ", data[i]);  // Шестнадцатеричный вывод
        if ((i + 1) % 16 == 0) std::cout << "\n" << std::string(name.size() + 2, ' ');
    }
    if (data.size() > 50) std::cout << "...";
    std::cout << std::endl;
}

// ========== Тесты для массивов ==========
void test_array_compression(const std::vector<byte>& original,
    const std::string& name,
    bool test_simple = true,
    bool test_improved = true) {
    std::cout << "\nTesting: " << name << std::endl;
    print_bytes_hex(original, "  Original");

    if (test_simple) {
        auto compressed = compress(original);
        auto decompressed = decompress(compressed);

        print_bytes(compressed, "  Simple RLE");
        std::cout << "    Ratio: " << std::fixed << std::setprecision(2)
            << (100.0 * compressed.size() / original.size()) << "%" << std::endl;
        assert(original == decompressed && "Simple RLE decompression failed!");
        std::cout << "  + Simple RLE: OK" << std::endl;
    }

    if (test_improved) {
        auto compressed_imp = compress_improved(original);
        auto decompressed_imp = decompress_improved(compressed_imp);

        print_bytes(compressed_imp, "  Improved RLE");
        std::cout << "    Ratio: " << std::fixed << std::setprecision(2)
            << (100.0 * compressed_imp.size() / original.size()) << "%" << std::endl;
        assert(original == decompressed_imp && "Improved RLE decompression failed!");
        std::cout << "  + Improved RLE: OK" << std::endl;
    }
}

void run_array_tests() {
    std::cout << "\n========== ARRAY TESTS ==========" << std::endl;

    // Тест 1: длинные повторы
    test_array_compression(
        std::vector<byte>(100, 'A'),  // 100 раз 'A'
        "100x 'A' (long repeats)"
    );

    // Тест 2: смесь повторов и одиночных
    test_array_compression(
        { 'A','A','A','B','C','D','D','D','E','F','G' },
        "AAA B C DDD E F G (mixed)"
    );

    // Тест 3: только одиночные (худший случай)
    std::vector<byte> unique;
    for (int i = 0; i < 50; ++i) unique.push_back(static_cast<byte>(i));
    test_array_compression(unique, "50 unique bytes (no repeats)");

    // Тест 4: короткие серии повторов
    test_array_compression(
        { 'A','A','B','B','C','C','D','D' },
        "AA BB CC DD (short runs - improved should win)"
    );

    // Тест 5: пустой массив
    test_array_compression({}, "Empty array");

    // Тест 6: длинная серия с разрывом на границе 255
    std::vector<byte> long_run(300, 'X');
    long_run.push_back('Y');
    test_array_compression(long_run, "300x 'X' + 'Y' (border at 255)");
}

// ========== Тесты для файлов ==========
void test_file_compression(const std::string& input_path,
    const std::string& display_name) {
    std::cout << "\n Testing file: " << display_name << std::endl;
    std::cout << "  Path: " << input_path << std::endl;

    // Проверяем существование файла
    std::ifstream check(input_path, std::ios::binary);
    if (!check) {
        std::cout << "  !  File not found, skipping..." << std::endl;
        return;
    }
    check.close();

    // Получаем размер
    check.open(input_path, std::ios::binary | std::ios::ate);
    size_t original_size = check.tellg();
    check.close();

    std::cout << "  Original size: " << original_size << " bytes" << std::endl;

    // Тестируем простую версию
    std::string simple_out = input_path + ".simple.rle";
    std::string simple_restored = input_path + ".simple.restored";

    auto start = std::chrono::high_resolution_clock::now();
    bool simple_ok = compress_file(input_path, simple_out);
    auto end = std::chrono::high_resolution_clock::now();
    auto simple_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    if (simple_ok) {
        std::ifstream f_out(simple_out, std::ios::binary | std::ios::ate);
        size_t simple_size = f_out.tellg();
        f_out.close();

        decompress_file(simple_out, simple_restored);
        std::cout << "  Simple RLE:   " << simple_size << " bytes ("
            << std::fixed << std::setprecision(2) << (100.0 * simple_size / original_size)
            << "%) [" << simple_time << " ms]" << std::endl;
    }
    else {
        std::cout << "  ! Simple RLE failed" << std::endl;
    }

    // Тестируем улучшенную версию
    std::string improved_out = input_path + ".improved.rle";
    std::string improved_restored = input_path + ".improved.restored";

    start = std::chrono::high_resolution_clock::now();
    bool improved_ok = compress_file_improved(input_path, improved_out);
    end = std::chrono::high_resolution_clock::now();
    auto improved_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    if (improved_ok) {
        std::ifstream f_out(improved_out, std::ios::binary | std::ios::ate);
        size_t improved_size = f_out.tellg();
        f_out.close();

        decompress_file_improved(improved_out, improved_restored);
        std::cout << "  Improved RLE: " << improved_size << " bytes ("
            << std::fixed << std::setprecision(2) << (100.0 * improved_size / original_size)
            << "%) [" << improved_time << " ms]" << std::endl;
    }
    else {
        std::cout << "  ! Improved RLE failed" << std::endl;
    }
}

void run_file_tests() {
    std::cout << "\n========== FILE TESTS ==========" << std::endl;

    // Создаем тестовые файлы, если их нет
    std::vector<std::pair<std::string, std::string>> test_files = {
        {"test_files/text_patterns.txt", "Text file with patterns"},
        {"test_files/random.bin", "Random binary data"},
        {"test_files/long_repeats.bin", "Long repeating sequences"},
        {"D:/Otus_Algo/RLE/tests/test_files/photo.jpg", "JPEG photo (if exists)"},     
        {"D:/Otus_Algo/RLE/tests/test_files/audio.m4a", "M4A audio (if exists)" },
        {"D:/Otus_Algo/RLE/tests/test_files/paint.bmp", "BMP picture (if exists)"},
        {"D:/Otus_Algo/RLE/tests/test_files/archive.zip", "ZIP archive (if exists)"}
    };

    for (const auto& [path, name] : test_files) {
        test_file_compression(path, name);
    }
}

// ========== Генерация тестовых файлов ==========
void generate_test_files() {
    std::cout << "\n Generating test files..." << std::endl;

    // Создаем папку
    system("mkdir -p test_files");

    // 1. Текст с паттернами
    std::ofstream text("test_files/text_patterns.txt");
    for (int i = 0; i < 1000; ++i) {
        text << "AAAAABBBCCCDDDDEEEEFFFFFGGGGGG ";
    }
    text.close();
    std::cout << "  + test_files/text_patterns.txt" << std::endl;

    // 2. Случайные данные
    std::ofstream random("test_files/random.bin", std::ios::binary);
    srand(42);
    for (int i = 0; i < 10000; ++i) {
        random.put(static_cast<char>(rand() % 256));
    }
    random.close();
    std::cout << "  + test_files/random.bin" << std::endl;

    // 3. Длинные повторы
    std::ofstream repeats("test_files/long_repeats.bin", std::ios::binary);
    for (int i = 0; i < 100; ++i) {
        for (int j = 0; j < 200; ++j) repeats.put('X');
        for (int j = 0; j < 100; ++j) repeats.put('Y');
        repeats.put('Z');
    }
    repeats.close();
    std::cout << "  + test_files/long_repeats.bin" << std::endl;
}

// ========== MAIN ==========
int main() {
    std::cout << "****************************************************" << std::endl;
    std::cout << "*         RLE Compression Algorithm Tests          *" << std::endl;
    std::cout << "****************************************************" << std::endl;

    // Генерируем тестовые файлы
    generate_test_files();

    // Запускаем все тесты
    run_array_tests();
    run_file_tests();

    std::cout << "\n+ All tests completed!" << std::endl;
    return 0;
}