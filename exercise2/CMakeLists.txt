cmake_minimum_required(VERSION 3.18)

project(reverse_index)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
  cmake_policy(SET CMP0135 NEW)
endif()

add_library(reverse_index_debug_build INTERFACE)
add_library(reverse_index_rel_build INTERFACE)
target_include_directories(reverse_index_debug_build INTERFACE include)
target_include_directories(reverse_index_rel_build INTERFACE include)

# compile options
target_compile_options(reverse_index_debug_build INTERFACE -Wall -Wextra -Werror -Wpedantic -pedantic -Wno-unused-function -g -march=native)
target_compile_options(reverse_index_rel_build INTERFACE -Wall -Wextra -Werror -Wpedantic -pedantic -Wno-unused-function -g -O3 -march=native -DNDEBUG)

add_library(reverse_index_files_debug OBJECT src/ast.cpp src/reverse_index.cpp src/parser.cpp)
add_library(reverse_index_files_opt OBJECT src/ast.cpp src/reverse_index.cpp src/parser.cpp)
target_link_libraries(reverse_index_files_debug PRIVATE reverse_index_debug_build)
target_link_libraries(reverse_index_files_opt PRIVATE reverse_index_rel_build)

add_executable(reverse_index src/main.cpp)
add_executable(reverse_index_opt src/main.cpp)

target_link_libraries(reverse_index PRIVATE reverse_index_debug_build reverse_index_files_debug)
target_link_libraries(reverse_index_opt PRIVATE reverse_index_rel_build reverse_index_files_opt)

add_subdirectory(tests)
add_subdirectory(bench)
