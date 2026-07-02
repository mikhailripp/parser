#include <algorithm>
#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "parser.hpp"
#include "reverse_index.hpp"
#include "ast.hpp"

void sort(std::vector<size_t> &in) {
    std::sort(in.begin(), in.end());
}

void expect_query_result(
    rev_index::RevIndex& index,
    std::string_view query_string,
    const std::vector<std::size_t>& expected,
    bool require_same_order = false
) {
    auto query = rev_index::parse_input(query_string);

    std::vector<std::size_t> actual;
    index.query(query, actual);
    if (!require_same_order) {
        sort(actual);
    }
    EXPECT_EQ(actual, expected) << "Query:   " << query_string;
}

TEST(reverse_index_test, single_letters) {
    std::string test_string = "a\na b\na b c";
    rev_index::RevIndex index(test_string);
    std::vector<std::size_t> res_a {0, 1, 2};
    std::vector<std::size_t> res_b {1, 2};
    std::vector<std::size_t> res_c {2};
    std::vector<std::size_t> result;
    index.query_single_word("a", result);
    sort(result);
    EXPECT_EQ(result, res_a);
    index.query_single_word("b", result);
    sort(result);
    EXPECT_EQ(result, res_b);
    index.query_single_word("c", result);
    sort(result);
    EXPECT_EQ(result, res_c);
}

TEST(reverse_index_test, long_words) {
    std::string lw0 = "Rindfleischetikettierungsueberwachungsaufgabenuebertragungsgesetz";
    std::string lw1 =
        "Donaudampfschifffahrtselektrizitaetenhauptbetriebswerkbauu"
        "nterbeamtengesellschaft";
    // welsh villag
    std::string lw2         = "Llanfairpwllgwyngyll";
    std::string test_string = lw0 + "\n" + lw1 + "\n" + lw2;
    rev_index::RevIndex index(test_string);
    std::vector<std::size_t> res0 {0};
    std::vector<std::size_t> res1 {1};
    std::vector<std::size_t> res2 {2};
    std::vector<std::size_t> result;
    index.query_single_word(lw0, result);
    EXPECT_EQ(result, res0);
    index.query_single_word(lw1, result);
    EXPECT_EQ(result, res1);
    index.query_single_word(lw2, result);
    EXPECT_EQ(result, res2);
}

TEST(reverse_index_test, normalization) {
    // last one contains an a
    std::string test_string = "hello\nHello\nHELLO\nHeLlO\nHello.\nhello,\nHallo";
    rev_index::RevIndex index {test_string};
    std::vector<std::size_t> expected {0, 1, 2, 3, 4, 5};
    std::vector<std::size_t> actual;
    index.query_single_word("hello", actual);
    sort(actual);
    EXPECT_EQ(actual, expected);

    actual.clear();
    index.query_single_word("HeLLo", actual);
    sort(actual);
    EXPECT_EQ(actual, expected);
}

TEST(reverse_index_test, more_punctuation) {
    std::string test_string = "hello, who is this?\n!Oh: not,; sure";
    rev_index::RevIndex index {test_string};
    std::vector<std::size_t> actual;
    index.query_single_word("hello", actual);
    EXPECT_EQ(actual, std::vector<std::size_t>{0});

    actual.clear();
    index.query_single_word("not", actual);
    EXPECT_EQ(actual, std::vector<std::size_t>{1});
}

TEST(reverse_index_test, empty_lines) {
    std::string test_string = "a\n\n\nb\nc\n";
    rev_index::RevIndex index {test_string};
    std::vector<std::size_t> res_a {0};
    std::vector<std::size_t> res_b {3};
    std::vector<std::size_t> res_c {4};
    std::vector<std::size_t> res;
    index.query_single_word("a", res);
    EXPECT_EQ(res, res_a);
    index.query_single_word("b", res);
    EXPECT_EQ(res, res_b);
    index.query_single_word("c", res);
    EXPECT_EQ(res, res_c);
}

TEST(reverse_index_test, query_single_nonexistent_word) {
    std::string test_string = "a\n\n\nb\nc\n";
    rev_index::RevIndex index {test_string};
    std::vector<std::size_t> res;

    index.query_single_word("d", res);

    EXPECT_TRUE(res.empty());
}

TEST(reverse_index_test, single_word_queries) {
    std::string input = "test\ntest\nnottest\ntest";
    rev_index::RevIndex index{input};

    expect_query_result(index, "\"empty\"", {});
    expect_query_result(index, "\"test\"", {0, 1, 3});
    expect_query_result(index, "\"TEST\"", {0, 1, 3});
    expect_query_result(index, "not \"test\"", {2});
}

TEST(reverse_index_test, full_negation) {
    std::string input = "a\nb\na a";
    rev_index::RevIndex index{input};

    expect_query_result(index, "not \"c\"", {0, 1, 2});

    std::string input_with_empty_lines = "a\nb\na a\n\n";
    rev_index::RevIndex index2{input_with_empty_lines};

    expect_query_result(index2, "not \"c\"", {0, 1, 2, 3, 4});
}

TEST(reverse_index_test, query_basic_and_or) {
    std::string input = "a\nb\na b\na b a b\nd";
    rev_index::RevIndex index{input};

    expect_query_result(index, "\"a\" and \"b\"", {2, 3});
    expect_query_result(index, "\"a\" or \"b\"", {0, 1, 2, 3});
}

TEST(reverse_index_test, query_ascending_descending) {
    std::string input = "a a\na\nb\na a a b";
    rev_index::RevIndex index{input};

    expect_query_result(index, "\"a\" ascending(\"a\")", {1, 0, 3}, true);
    expect_query_result(index, "\"a\" descending(\"a\")", {3, 0, 1}, true);
}

TEST(reverse_index_test, query_ascending_descending_unrelated_word) {
    std::string input = "a a\na\nb\na a a b";
    rev_index::RevIndex index{input};

    expect_query_result(index, "\"b\" ascending(\"a\")", {2, 3}, true);
    expect_query_result(index, "\"b\" descending(\"a\")", {3, 2}, true);
    expect_query_result(index, "\"b\" descending(\"wtf\")", {2, 3});

    input = "a a\na \nb\na a a\na a a a";
    rev_index::RevIndex index2{input};

    expect_query_result(index2, "not \"c\" descending(\"b\")", {0, 1, 2, 3, 4});
}

TEST(reverse_index_test, query_range) {
    std::string input = "a a\na \nb\na a a\na a a a";
    rev_index::RevIndex index{input};

    expect_query_result(index, "not \"c\"", {0, 1, 2, 3, 4});
    expect_query_result(index, "\"a\" descending(\"a\", 2, 3)", {3, 0}, true);
    expect_query_result(index, "\"a\" descending(\"a\", 4, 4)", {4}, true);
    expect_query_result(index, "\"a\" descending(\"a\", 4, 0)", {}, true);
}

TEST(reverse_index_test, query_range_unrelated_word) {
    std::string input = "a a\na \nb\na a a\na a a a";
    rev_index::RevIndex index{input};

    expect_query_result(index, "not \"c\" descending(\"a\", 2, 3)", {3, 0}, true);
    expect_query_result(index, "not \"c\" descending(\"a\", 4, 4)", {4}, true);
    expect_query_result(index, "not \"c\" descending(\"a\", 4, 0)", {}, true);
    expect_query_result(index, "not \"c\" descending(\"x\", 0, 1)", {0, 1, 2, 3, 4});
    expect_query_result(index, "not \"c\" descending(\"x\", 1, 10)", {});
}

const std::string larger_input =
    "a test\n"
    "a a a\n"
    "\n"
    "test test test\n"
    "b test\n"
    "b b b a b\n"
    "b test c test b\n"
    "c c a a\n"
    "";

TEST(reverse_index_test, complex_queries) {
    rev_index::RevIndex index{larger_input};

    expect_query_result(index, "not \"test\" and \"a\" and not \"c\"", {1, 5});
    expect_query_result(index, "\"y\" or not \"a\" or \"x\" or not \"b\"", {0, 1, 2, 3, 4, 6, 7, 8});
    expect_query_result(index, "\"test\" or not (\"a\" or \"b\")", {0, 2, 3, 4, 6, 8});
    expect_query_result(index, "not \"a\" and (\"a\" or (not \"test\" and not \"b\" and not \"c\"))", {2, 8});

    expect_query_result(index, "\"y\" or not \"a\" or \"x\" or not \"b\" ascending(\"x\", 0, 2)", {0, 1, 2, 3, 4, 6, 7, 8});
    expect_query_result(index, "(not \"a\" or \"c\" or \"d\") and (\"a\" or (\"test\" and not \"b\" and not \"c\")) ascending(\"test\")", {7, 3}, true);
}

TEST(reverse_index_test, many_negations) {
    rev_index::RevIndex index{larger_input};

    expect_query_result(index, "not (not \"test\" and not not \"a\")", {0, 2, 3, 4, 6, 8});
    expect_query_result(index, "not \"c\" and not not (\"a\" or not not not \"b\")", {0, 1, 2, 3, 5, 8});
    expect_query_result(index, "not (not not (not \"a\" or not \"c\" or \"d\") and (\"a\" or not (\"test\" and not not \"b\" and not \"c\")))", {4, 7});
}
