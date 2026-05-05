# CMakeList.txt : CMake project for RLE, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("RLE")

# Add source to this project's executable.
add_executable (RLE "src/main.cpp" "src/rle.cpp" "headers/rle.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET RLE PROPERTY CXX_STANDARD 20)
endif()

# Указываем где искать заголовки
target_include_directories(RLE PRIVATE
    ${CMAKE_SOURCE_DIR}/headers
    ${CMAKE_SOURCE_DIR}/src    
)

# TODO: Add tests and install targets if needed.
