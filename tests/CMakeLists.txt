# tests/CMakeLists.txt
cmake_minimum_required(VERSION 3.10)
project(RLE_Tests)

set(CMAKE_CXX_STANDARD 17)

# Тестовая программа
add_executable(run_tests test_runner.cpp)

# Линкуем с общей библиотекой
target_link_libraries(run_tests rle_lib)

# Добавляем путь к заголовкам (наследуется от rle_lib, но на всякий случай)
target_include_directories(run_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/headers
)