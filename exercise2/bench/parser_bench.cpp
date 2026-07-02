
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include <benchmark/benchmark.h>

#include "bench_utils.hpp"
#include "query_generator.hpp"


const static std::string input = get_input();

static void parsing_small(benchmark::State &state){

  QueryGenerator generator{std::string_view(input)};
  std::vector<std::size_t> res;
  auto temp = generator.generate_random_expression(2);
  auto query_string = generator.generate_query(temp.get(), nullptr, true, false);
  
  for(auto _ : state){
    auto res = rev_index::parse_input(query_string);
    std::size_t depth = res.depth();
    if (depth != 2) {
      std::cerr << "Query was incorrectly parsed: " << query_string << std::endl;
      std::cerr << "Result: " << res.to_string() << std::endl;
    }
    benchmark::DoNotOptimize(depth);
  }

}
BENCHMARK(parsing_small);

static void parsing_medium(benchmark::State &state){

  QueryGenerator generator{std::string_view(input)};
  std::vector<std::size_t> res;
  auto temp = generator.generate_random_expression(5);
  auto query_string = generator.generate_query(temp.get(), nullptr, true, false);
  
  for(auto _ : state){
    auto res = rev_index::parse_input(query_string);
    std::size_t depth = res.depth();
    if (depth != 5) {
      std::cerr << "Query was incorrectly parsed: " << query_string << std::endl;
      std::cerr << "Result: " << res.to_string() << std::endl;
    }
    benchmark::DoNotOptimize(depth);
  }

}
BENCHMARK(parsing_medium);

static void parsing_big(benchmark::State &state){

  QueryGenerator generator{std::string_view(input)};
  std::vector<std::size_t> res;
  auto temp = generator.generate_random_expression(15);
  auto query_string = generator.generate_query(temp.get(), nullptr, true, false);

  for(auto _ : state){
    auto res = rev_index::parse_input(query_string);
    std::size_t depth = res.depth();
    if (depth != 15) {
      std::cerr << "Query was incorrectly parsed: " << query_string << std::endl;
      std::cerr << "Result: " << res.to_string() << std::endl;
    }
    benchmark::DoNotOptimize(depth);
  }

}
BENCHMARK(parsing_big);
