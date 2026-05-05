#include <iostream>
#include <fstream>
#include "rle.h"

int main() {
    
    // Тест: 10 байтов 'A', потом 300 байтов 'B', потом 'C', 'D', 'E'
    using namespace rle;
    /*
    std::vector<unsigned char> original;
    for (int i = 0; i < 10; ++i) original.push_back('A');
    for (int i = 0; i < 300; ++i) original.push_back('B');
    original.push_back('C');
    original.push_back('D');
    original.push_back('E');

    auto compressed = rle_compress(original);
    auto decompressed = rle_decompress(compressed);

    std::cout << "Original size: " << original.size() << " bytes\n";
    std::cout << "Compressed size: " << compressed.size() << " bytes\n";
    std::cout << "Decompressed matches: " << (original == decompressed ? "YES" : "NO") << "\n";

    // Посмотрим, как разбились 300 'B'
    std::cout << "\nCompressed pairs (byte, count):\n";
    for (size_t i = 0; i < compressed.size(); i += 2) {
        std::cout << "'" << compressed[i] << "' -> " << (int)compressed[i + 1] << "\n";
    }*/
    // Создаем тестовый файл с 180 'A'
    std::ofstream test("test.txt", std::ios::binary);
    for (int i = 0; i < 180; ++i) test.put('A');
    test.close();

    // Сжимаем
    compress_file("test.txt", "test.rle");

    // Смотрим размеры
    std::ifstream original("test.txt", std::ios::binary | std::ios::ate);
    std::ifstream compressed("test.rle", std::ios::binary | std::ios::ate);

    std::cout << "Original: " << original.tellg() << " bytes\n";
    std::cout << "Compressed: " << compressed.tellg() << " bytes\n";
    // Compressed будет 2 байта (A + 180) -> 180 представится как 180 < 255, ок

    // Распаковываем обратно
    decompress_file("test.rle", "test_unpacked.txt");

    // Проверяем, что совпадает
    // (сравниваем файлы - вручную или через diff)

    return 0;
}