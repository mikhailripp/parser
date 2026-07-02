#include <cstdint>
#include <gtest/gtest.h>
#include <string>

#include "parser.hpp"
#include "parser_definitions.hpp"

std::string word(std::string w) {
  return "\"" + w + "\"";
}

std::pair<bool, std::size_t> expect_error(const std::string& query) {
  try {
    rev_index::parse_input(query);
    return {false, 0};
  } catch (const rev_index::ParseException& e) {
    return {true, e.position};
  }
}

TEST(parser_test, parse_single_word) {
  const std::string query = word("test");
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), word("test"));
  EXPECT_EQ(res.depth(), 1);
}

TEST(parser_test, parse_not) {
  const std::string query = "not " + word("test");
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(not " + word("test") + ")");
  EXPECT_EQ(res.depth(), 2);

  const std::string query_double_negated = "not not " + word("test");
  res = rev_index::parse_input(query_double_negated);
  EXPECT_EQ(res.to_string(), "(not (not " + word("test") + "))");
  EXPECT_EQ(res.depth(), 3);
}

TEST(parser_test, parse_or) {
  const std::string query = word("a") + " or " + word("b");
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(" + word("a") + " or " + word("b") + ")");
  EXPECT_EQ(res.depth(), 2);
}

TEST(parser_test, parse_and) {
  const std::string query = word("a") + " and " + word("b");
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(" + word("a") + " and " + word("b") + ")");
  EXPECT_EQ(res.depth(), 2);
}

TEST(parser_test, enforce_parentheses_when_ambiguous) {
  const std::string ambiguous_query = word("a") + " and " + word("b") + " or " + word("c");
  auto [did_throw, pos] = expect_error(ambiguous_query);
  EXPECT_TRUE(did_throw) << ambiguous_query;
  EXPECT_EQ(pos, 12);

  const std::string unambiguous_query_left = "(" + word("a") + " and " + word("b") + ")" + " or " + word("c");
  auto res = rev_index::parse_input(unambiguous_query_left);
  EXPECT_EQ(res.to_string(), "(" + unambiguous_query_left + ")");
  EXPECT_EQ(res.depth(), 3);

  const std::string unambiguous_query_right = word("a") + " and " + "(" + word("b") + " or " + word("c") + ")";
  res = rev_index::parse_input(unambiguous_query_right);
  EXPECT_EQ(res.to_string(), "(" + unambiguous_query_right + ")");
  EXPECT_EQ(res.depth(), 3);
}

TEST(parser_test, and_chain) {
  const std::string query = word("a") + " and " + word("b") + " and " + word("c") + " and " + word("d");
  
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(((" + word("a") + " and " + word("b") + ")" + " and " + word("c") + ")" + " and " + word("d") + ")");
  EXPECT_EQ(res.depth(), 4);
}

TEST(parser_test, or_chain) {
  const std::string query = word("a") + " or " + word("b") + " or " + word("c") + " or " + word("d");
  
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(((" + word("a") + " or " + word("b") + ")" + " or " + word("c") + ")" + " or " + word("d") + ")");
  EXPECT_EQ(res.depth(), 4);
}

TEST(parser_test, complex_term) {
  const std::string query = "not " + word("a") + " and " + word("b") + " and (" + word("c") + " or not not " + word("d") + ")";

  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "(((not " + word("a") + ") and " + word("b") + ") and (" + word("c") + " or (not (not " + word("d") + "))))");
  EXPECT_EQ(res.depth(), 5);
}

TEST(parser_test, many_parantheses) {
  const std::string query = "(( ((not (" + word("a") + "))) and (((" + word("b") + "))) ))";

  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "((not " + word("a") + ") and " + word("b") + ")");
  EXPECT_EQ(res.depth(), 3);
}

TEST(parser_test, orderby_no_range) {
  std::string query = word("test") + "ascending" + "(" + word("test") + ")";
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), word("test") + " ascending (" + word("test") + ")");
  EXPECT_EQ(res.depth(), 1);

  query = word("test") + "descending" + "(" + word("test") + ")";
  res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), word("test") + " descending (" + word("test") + ")");
  EXPECT_EQ(res.depth(), 1);
}

TEST(parser_test, orderby_range) {
  uint32_t lower = 0;
  uint32_t upper = 3;
  std::string query = word("test") + "ascending" + "(" + word("test") + "," + std::to_string(lower) + "," + std::to_string(upper) + ")";
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), word("test") + " ascending (" + word("test") + ", " + std::to_string(lower) + ", " + std::to_string(upper) + ")");
  EXPECT_EQ(res.depth(), 1);

  query = word("test") + "descending" + "(" + word("test") + "," + std::to_string(lower) + "," + std::to_string(upper) + ")";
  res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), word("test") + " descending (" + word("test") + ", " + std::to_string(lower) + ", " + std::to_string(upper) + ")");
  EXPECT_EQ(res.depth(), 1);
}

TEST(parser_test, extra_parentheses) {
  const std::string query = "((((not " + word("a") + ")) and " + word("b") + "))";
  auto res = rev_index::parse_input(query);
  EXPECT_EQ(res.to_string(), "((not " + word("a") + ")" + " and " + word("b") + ")");
  EXPECT_EQ(res.depth(), 3);
}

TEST(parser_test, non_matching_parentheses) {
  const std::string query = "(((" + word("a") + "))"; // closing paranthese is missing
  auto [did_throw, pos] = expect_error(query);
  EXPECT_TRUE(did_throw) << query;
  EXPECT_EQ(pos, 8);
}

TEST(parser_test, premature_end) {
  const std::string query = word("a") + " and"; // ends too early
  auto [did_throw, pos] = expect_error(query);
  EXPECT_TRUE(did_throw) << query;
  EXPECT_EQ(pos, 7);
}

TEST(parser_test, invalid_token) {
  const std::string query = word("a") + " aand " + word("b"); // typo in and
  auto [did_throw, pos] = expect_error(query);
  EXPECT_TRUE(did_throw) << query;
  EXPECT_EQ(pos, 4);
}

TEST(parser_test, range_number_overflow) {
  const std::string query = word("a") + "ascending(" + word("b") +",0,4294967296)"; // uint32_t max + 1
  auto [did_throw, pos] = expect_error(query);
  EXPECT_TRUE(did_throw) << query;
  EXPECT_EQ(pos, 19);
}
