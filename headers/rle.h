#pragma once
#include <vector>
#include <cstdint>
#include <string>

namespace rle {

    using byte = uint8_t;

    // ===== Обычный RLE (массивы) =====

    /** Сжатие массива: [байт][длина]..., длина <= 255 */
    std::vector<byte> compress(const std::vector<byte>& input);

    /** Распаковка массива */
    std::vector<byte> decompress(const std::vector<byte>& input);

    // ===== Улучшенный RLE (массивы) =====

    /** Сжатие: [+длина][байт] или [-длина][байт1][байт2]..., |длина| <= 127 */
    std::vector<byte> compress_improved(const std::vector<byte>& input);

    /** Распаковка улучшенного RLE */
    std::vector<byte> decompress_improved(const std::vector<byte>& input);

    // ===== Файлы (обычный RLE) =====

    /** Потоковое сжатие файла, размер буфера настраивается */
    bool compress_file(const std::string& input_path,
        const std::string& output_path,
        size_t buffer_size = 65536);

    /** Потоковая распаковка файла */
    bool decompress_file(const std::string& input_path,
        const std::string& output_path);

    // ===== Файлы (улучшенный RLE) =====

    /** Сжатие файла улучшенным RLE (вся операция в памяти) */
    bool compress_file_improved(const std::string& input_path,
        const std::string& output_path);

    /** Распаковка файла улучшенным RLE (вся операция в памяти) */
    bool decompress_file_improved(const std::string& input_path,
        const std::string& output_path);

}