#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include <benchmark/benchmark.h>

#include "bench_utils.hpp"
#include "query_generator.hpp"
#include "../include/reverse_index.hpp"


void validate_result(QueryGenerator& generator, const TemplateNode& query, const std::string& query_str, std::vector<std::size_t> result) {
  if(!generator.validate_sample(&query, nullptr, query_str, result)) {
    for(auto l : result) {
      std::cout << l << " ";
    }
    std::cout << std::endl;
    std::abort();
  }
}

const static std::string input = get_input();

static void single_word(benchmark::State &state) {
  QueryGenerator generator{std::string_view(input)};
  auto word = generator.pick_random_word();
  rev_index::RevIndex ri{input};
  std::vector<std::size_t> res;
  
  for(auto _ : state) {
    ri.query_single_word(word, res);
    res.clear();
  }

}
BENCHMARK(single_word);

static void index_preprocessing(benchmark::State &state) {
  QueryGenerator generator{std::string_view(input)};
  auto template_query = ExprTemplateBuilder::temp_word().build();
  auto query = generator.generate_query(template_query.get(), {}, false, true);
  std::vector<std::size_t> res;
  
  for(auto _ : state) {
    rev_index::RevIndex ri{input};
    ri.query(rev_index::parse_input(query), res);

    state.PauseTiming();
    validate_result(generator, *template_query, query, res);
    res.clear();
    state.ResumeTiming();
  }
}
BENCHMARK(index_preprocessing);

static void not_chain(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().not_().not_().not_().not_().not_().not_().build();
  batch_queries(state, 10000, input, template_query.get(), false);
}
BENCHMARK(not_chain);

static void and_bench(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().and_(ExprTemplateBuilder::temp_word()).build();
  batch_queries(state, 10000, input, template_query.get(), false);
}
BENCHMARK(and_bench);

static void or_bench(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word()).build();
  batch_queries(state, 10000, input, template_query.get(), false);
}
BENCHMARK(or_bench);

static void single_not(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().not_().build();
  batch_queries(state, 1000, input, template_query.get(), false);
}
BENCHMARK(single_not);

static void combined_query(benchmark::State &state) {
  // (not _ or not _) and (_ or (_ and _))
  auto template_query = ExprTemplateBuilder::temp_word().not_().or_(ExprTemplateBuilder::temp_word().not_())
                        .and_(ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word().and_(ExprTemplateBuilder::temp_word()))).build();
  batch_queries(state, 10000, input, template_query.get(), false);
}
BENCHMARK(combined_query);

static void combined_query_frequent_words(benchmark::State &state) {
  //  not (_ or _) and _ and (_ or not _)
  auto template_query = ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word()).not_()
                        .and_(ExprTemplateBuilder::temp_word()).and_(ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word().not_())).build();
  batch_queries(state, 10000, input, template_query.get(), false, true);
}
BENCHMARK(combined_query_frequent_words);


// Now with orderby

static void ordered_word_query(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().build();
  batch_queries(state, 10000, input, template_query.get(), true);
}
BENCHMARK(ordered_word_query);

static void ordered_single_not(benchmark::State &state) {
  auto template_query = ExprTemplateBuilder::temp_word().not_().build();
  batch_queries(state, 1000, input, template_query.get(), true);
}
BENCHMARK(ordered_single_not);

static void ordered_combined_query(benchmark::State &state) {
  // (not _ or not _) and (_ or (_ and _))
  auto template_query = ExprTemplateBuilder::temp_word().not_()
                            .or_(ExprTemplateBuilder::temp_word().not_())
                        .and_(ExprTemplateBuilder::temp_word()
                            .or_(ExprTemplateBuilder::temp_word()
                                .and_(ExprTemplateBuilder::temp_word()))).build();
  batch_queries(state, 10000, input, template_query.get(), true);
}
BENCHMARK(ordered_combined_query);


static void ordered_combined_query_frequent_words(benchmark::State &state) {
  //  not (_ or _) and _ and (_ or not _)
  auto template_query = ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word()).not_()
                        .and_(ExprTemplateBuilder::temp_word()).and_(ExprTemplateBuilder::temp_word().or_(ExprTemplateBuilder::temp_word().not_())).build();
  batch_queries(state, 10000, input, template_query.get(), true, true);
}
BENCHMARK(ordered_combined_query_frequent_words);

static void random_small_query(benchmark::State &state) {
  batch_random_queries(state, 5000, input, 3, false);
}
BENCHMARK(random_small_query);

static void random_big_query(benchmark::State &state) {
  batch_random_queries(state, 2000, input, 10, false);
}
BENCHMARK(random_big_query);

static void ordered_random_small_query(benchmark::State &state) {
  batch_random_queries(state, 2000, input, 3, true);
}
BENCHMARK(ordered_random_small_query);

static void ordered_random_big_query(benchmark::State &state) {
  batch_random_queries(state, 2000, input, 10, true);
}
BENCHMARK(ordered_random_big_query);

static void random_small_query_frequent_words(benchmark::State &state) {
  batch_random_queries(state, 2000, input, 3, false, true);
}
BENCHMARK(random_small_query_frequent_words);

static void ordered_random_small_query_frequent_words(benchmark::State &state) {
  batch_random_queries(state, 2000, input, 3, true, true);
}
BENCHMARK(ordered_random_small_query_frequent_words);


BENCHMARK_MAIN();
