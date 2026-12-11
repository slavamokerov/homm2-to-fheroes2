cmake_minimum_required(VERSION 3.16)
project(homm2-to-fheroes2 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# clangd / clang-tidy / Qt Creator read the compilation database.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(ZLIB REQUIRED)

add_library(h2core STATIC
    src/homm2_save.cpp
    src/fheroes2_save.cpp
    src/convert.cpp
)
target_include_directories(h2core PUBLIC src)
target_link_libraries(h2core PUBLIC ZLIB::ZLIB)
if(NOT MSVC)
    target_compile_options(h2core PRIVATE -Wall -Wextra)
endif()

add_executable(homm2-to-fheroes2 src/main.cpp)
target_link_libraries(homm2-to-fheroes2 PRIVATE h2core)

# Developer probe: prints the parsed save and the converted world
# (tools/save_probe.cpp). Not a test — manual investigation tool.
add_executable(save_probe tools/save_probe.cpp)
target_link_libraries(save_probe PRIVATE h2core)

enable_testing()
add_executable(core_test tests/core_test.cpp)
target_link_libraries(core_test PRIVATE h2core)
target_compile_definitions(core_test PRIVATE
    FIXTURES_DEFAULT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
add_test(NAME core_test COMMAND core_test)

# libFuzzer harness for the save parser/converter: the converter parses
# untrusted binary input (save files), so it is fuzzed. Built with clang:
#   cmake -S . -B build-fuzz -G Ninja -DH2_FUZZ=ON \
#       -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
# The fuzzer/address flags live on the target, not in CMAKE_CXX_FLAGS:
# libFuzzer provides its own main(), so global flags break CMake's
# compiler-check test program ("multiple definition of main").
option(H2_FUZZ "Build the libFuzzer harness" OFF)
if(H2_FUZZ)
    add_executable(fuzz_convert tests/fuzz_convert.cpp)
    target_link_libraries(fuzz_convert PRIVATE h2core)
    target_compile_options(fuzz_convert PRIVATE -fsanitize=fuzzer,address -fno-omit-frame-pointer)
    target_link_options(fuzz_convert PRIVATE -fsanitize=fuzzer,address)
endif()
