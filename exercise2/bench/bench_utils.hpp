#ifndef BENCH_UTILS_HPP
#define BENCH_UTILS_HPP

#include "ast.hpp"
#include "benchmark/benchmark.h"
#include "query_generator.hpp"
#include "reverse_index.hpp"
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <ostream>
#include <sstream>
#include <vector>

std::string get_input() {
  std::ifstream t {"data/bibel.txt"};
  if (!t) {
    std::cerr << "Couldn't find input data!\nNote: ensure you are either in the source directory or the build directory" << std::endl;
    std::abort();
  }

  std::stringstream input;
  input << t.rdbuf();
  return input.str();
}

void batch_queries(benchmark::State& state, std::size_t batch_size, const std::string& input, TemplateNode *query_template, bool generate_order, bool prefer_frequent_words = false) {
  QueryGenerator generator{input};
  rev_index::RevIndex id{input};
  std::size_t batch_counter = 0;
  std::vector<std::size_t> res;
  if (prefer_frequent_words) {
    generator.prefer_frequent_words();
  }

  std::mt19937 rng;
  std::uniform_int_distribution<std::size_t> random(0, batch_size - 1);

  std::vector<std::string> query_strings;
  std::vector<decltype(rev_index::parse_input(""))> queries;

  for(auto _ : state) {
    res.clear();
    if (batch_counter == 0) {
      state.PauseTiming();
      std::size_t test_index = random(rng);
      TemplateOrder ord;

      query_strings.clear();
      queries.clear();
      query_strings.reserve(batch_size);
      for (size_t i = 0; i < batch_size; ++i) {
        query_strings.push_back(generator.generate_query(query_template, &ord, generate_order, i == test_index));
        queries.push_back(rev_index::parse_input(query_strings.back()));
      }

      const std::string& query_string = query_strings[test_index];
      const auto& query = queries[test_index];
      id.query(query, res);

      if(!generator.validate_sample(query_template, generate_order ? &ord : nullptr, query_string, res)) {
        std::abort();
      }
      state.ResumeTiming();
    }

    id.query(queries.at(batch_counter), res);
    batch_counter++;
    if (batch_counter == batch_size) {
      batch_counter = 0;
    }
  }
}

void batch_random_queries(benchmark::State& state, std::size_t batch_size, const std::string& input, size_t depth, bool generate_order, bool prefer_frequent_words = false) {
  QueryGenerator generator{input};
  rev_index::RevIndex id{input};
  std::size_t batch_counter = 0;
  std::vector<std::size_t> res;
  if (prefer_frequent_words) {
    generator.prefer_frequent_words();
  }

  std::mt19937 rng;
  std::uniform_int_distribution<std::size_t> random(0, batch_size - 1);

  std::unique_ptr<TemplateNode> query_template;
  std::vector<std::string> query_strings;
  std::vector<decltype(rev_index::parse_input(""))> queries;

  for(auto _ : state) {
    res.clear();
    if (batch_counter == 0) {
      state.PauseTiming();
      std::size_t test_index = random(rng);
      TemplateOrder ord;

      query_strings.clear();
      queries.clear();
      query_strings.reserve(batch_size);
      for (size_t i = 0; i < batch_size; ++i) {
        auto temp = generator.generate_random_expression(depth);
        query_strings.push_back(generator.generate_query(temp.get(), &ord, generate_order, i == test_index));
        queries.push_back(rev_index::parse_input(query_strings.back()));
        if (i == test_index) {
          query_template = std::move(temp);
        }
      }

      const std::string& query_string = query_strings[test_index];
      const auto& query = queries[test_index];
      id.query(query, res);

      if(!generator.validate_sample(query_template.get(), generate_order ? &ord : nullptr, query_string, res)) {
        std::abort();
      }
      state.ResumeTiming();
    }

    id.query(queries.at(batch_counter), res);
    batch_counter++;
    if (batch_counter == batch_size) {
      batch_counter = 0;
    }
  }
}
#endif
