#include "rle.h"
#include <iostream>
#include <filesystem>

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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }

    std::string mode = argv[1];
    bool success = false;

    if (mode == "-c" && argc == 4) {
        success = rle::compress_file(argv[2], argv[3]);
    }
    else if (mode == "-d" && argc == 4) {
        success = rle::decompress_file(argv[2], argv[3]);
    }
    else if (mode == "-C" && argc == 4) {
        success = rle::compress_file_improved(argv[2], argv[3]);
    }
    else if (mode == "-D" && argc == 4) {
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

    return success ? 0 : 1;
}