#include "rle.h"
#include <iostream>
#include <sstream>   // для std::ostringstream
#include <iomanip>   // для std::fixed, std::setprecision
#include <string>    // для std::string
#include <chrono>
#include <filesystem>

namespace fs = std::filesystem;

/**
 * @brief Выводит справку по использованию программы
 * @param prog_name Имя программы (argv[0])
 */
void print_usage(const char* prog_name);

/**
 * @brief Преобразует размер в байтах в человеко-читаемый формат
 * @param bytes Размер в байтах
 * @return Строка вида "1.5 KB", "2.34 MB" и т.д. 
 */
std::string format_size(size_t bytes);

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }

    std::string mode = argv[1];
    bool success = false;
    auto start = std::chrono::high_resolution_clock::now();

    if (mode == "-c" && argc == 4) {
        std::cout << "Compressing (simple RLE)..." << std::endl;
        success = rle::compress_file(argv[2], argv[3]);
    }
    else if (mode == "-d" && argc == 4) {
        std::cout << "Decompressing (simple RLE)..." << std::endl;
        success = rle::decompress_file(argv[2], argv[3]);
    }
    else if (mode == "-C" && argc == 4) {
        std::cout << "Compressing (improved RLE)..." << std::endl;
        success = rle::compress_file_improved(argv[2], argv[3]);
    }
    else if (mode == "-D" && argc == 4) {
        std::cout << "Decompressing (improved RLE)..." << std::endl;
        success = rle::decompress_file_improved(argv[2], argv[3]);
    }
    else if (mode == "-h" || mode == "--help") {
        print_usage(argv[0]);
        return 0;
    }
    else {
        std::cerr << "Error: Invalid arguments\n";
        print_usage(argv[0]);
        return 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    if (success) {
        std::error_code ec;
        size_t output_size = fs::file_size(argv[3], ec);
        std::cout << "Done! Output size: " << format_size(output_size)
            << " (" << duration << " ms)" << std::endl;
    }
    else {
        std::cerr << "Operation failed!" << std::endl;
    }

    return success ? 0 : 1;
}

// ============================================================================
// Реализации вспомогательных функций
// ============================================================================

void print_usage(const char* prog_name) {
    std::cout << "RLE File Compressor/Decompressor\n"
        << "Usage:\n"
        << "  " << prog_name << " -c <input> <output>        Compress using simple RLE\n"
        << "  " << prog_name << " -d <input> <output>        Decompress using simple RLE\n"
        << "  " << prog_name << " -C <input> <output>        Compress using improved RLE\n"
        << "  " << prog_name << " -D <input> <output>        Decompress using improved RLE\n"
        << "  " << prog_name << " -h                         Show this help\n"
        << "\nExamples:\n"
        << "  " << prog_name << " -c file.txt file.rle\n"
        << "  " << prog_name << " -d file.rle file.txt\n"
        << "  " << prog_name << " -C photo.bmp photo.rle\n";
}

std::string format_size(size_t bytes) {
    const char* units[] = { "B", "KB", "MB", "GB" };
    int unit_idx = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit_idx < 3) {
        size /= 1024.0;
        ++unit_idx;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(unit_idx == 0 ? 0 : 2) << size << " " << units[unit_idx];
    return oss.str();
}
