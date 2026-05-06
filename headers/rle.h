#pragma once
#include <vector>
#include <cstdint>
#include <string>

namespace rle {

    using byte = uint8_t;

    // Работа с массивами
    std::vector<byte> compress(const std::vector<byte>& input);
    std::vector<byte> decompress(const std::vector<byte>& input);

    std::vector<byte> compress_improved(const std::vector<byte>& input);
    std::vector<byte> decompress_improved(const std::vector<byte>& input);


    // Работа с файлами
    bool compress_file(const std::string& input_path,
        const std::string& output_path,
        size_t buffer_size = 65536);  // 64 KB default

    bool decompress_file(const std::string& input_path,
        const std::string& output_path);

    // Файловые операции для улучшенной версии
    bool compress_file_improved(const std::string& input_path,
        const std::string& output_path);
    bool decompress_file_improved(const std::string& input_path,
        const std::string& output_path);
	
}//namespace rle
