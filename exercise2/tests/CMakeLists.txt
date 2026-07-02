include(FetchContent)

FetchContent_Declare(
  googletest EXCLUDE_FROM_ALL SYSTEM
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

include(GoogleTest)

function(googletest_file name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE reverse_index_files_debug reverse_index_debug_build GTest::gtest_main m)
  target_include_directories(${name} PRIVATE ../tests)
  gtest_discover_tests(${name})
endfunction()

googletest_file(reverse_index_test reverse_index_test.cpp)
googletest_file(parser_test parser_test.cpp)
googletest_file(tokenizer_test tokenizer_test.cpp)
