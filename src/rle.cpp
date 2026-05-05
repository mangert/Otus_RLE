#include <vector>
#include <iostream>
#include <fstream>
#include "rle.h"

namespace rle {

    namespace {
        constexpr byte MAX_RUN_LENGTH = 255;

        void write_pair(std::ofstream& out, byte b, byte len) {
            out.put(static_cast<char>(b));
            out.put(static_cast<char>(len));
        }
    }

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

    std::vector<byte> decompress(const std::vector<byte>& input) {
        std::vector<byte> output;

        for (size_t i = 0; i + 1 < input.size(); i += 2) {
            byte value = input[i];
            byte count = input[i + 1];
            output.insert(output.end(), count, value);
        }

        return output;
    }

    bool compress_file(const std::string& input_path,
        const std::string& output_path,
        size_t buffer_size) {
        std::ifstream input(input_path, std::ios::binary);
        std::ofstream output(output_path, std::ios::binary);

        if (!input || !output) {
            std::cerr << "Error: Cannot open files" << std::endl;
            return false;
        }

        struct State {
            byte current_byte = 0;
            byte current_count = 0;
        } state;

        std::vector<byte> buffer(buffer_size);

        while (input) {
            input.read(reinterpret_cast<char*>(buffer.data()), buffer.size());
            size_t bytes_read = input.gcount();

            for (size_t i = 0; i < bytes_read; ++i) {
                byte b = buffer[i];

                if (state.current_count == 0) {
                    state.current_byte = b;
                    state.current_count = 1;
                }
                else if (b == state.current_byte && state.current_count < MAX_RUN_LENGTH) {
                    ++state.current_count;
                }
                else {
                    write_pair(output, state.current_byte, state.current_count);
                    state.current_byte = b;
                    state.current_count = 1;
                }
            }
        }

        if (state.current_count > 0) {
            write_pair(output, state.current_byte, state.current_count);
        }

        return true;
    }

    bool decompress_file(const std::string& input_path,
        const std::string& output_path) {
        std::ifstream input(input_path, std::ios::binary);
        std::ofstream output(output_path, std::ios::binary);

        if (!input || !output) {
            std::cerr << "Error: Cannot open files" << std::endl;
            return false;
        }

        while (input) {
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

            for (byte i = 0; i < count; ++i) {
                output.put(static_cast<char>(b));
            }
        }

        return true;
    }
} //namespace rle