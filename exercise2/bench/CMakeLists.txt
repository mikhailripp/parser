set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  googlebench EXCLUDE_FROM_ALL
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG afa23b7699c17f1e26c88cbf95257b20d78d6247
)
FetchContent_MakeAvailable(googlebench)

target_compile_options(benchmark PRIVATE -O3 -march=native -DNDEBUG)

add_library(bench_utils OBJECT query_generator.cpp)
target_include_directories(bench_utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

function(googlebench_file name)
	add_executable(${name} ${ARGN})
	target_link_libraries(${name} PRIVATE reverse_index_files_opt bench_utils reverse_index_rel_build benchmark::benchmark_main m)
endfunction()

googlebench_file(query_bench query_bench.cpp)
googlebench_file(parser_bench parser_bench.cpp)

# copy benchmark data, so bench is executable from build dir
file(COPY ../data DESTINATION ${CMAKE_BINARY_DIR})
