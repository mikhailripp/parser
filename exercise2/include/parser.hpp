#ifndef PARSER_H
#define PARSER_H

#include <memory>
#include <optional>
#include <cstdint>
#include <string_view>

#include "parser_definitions.hpp"
#include "ast.hpp"

namespace rev_index {

class Tokenizer {
public:
  Tokenizer(std::string_view input);

  std::optional<Token> next_token();

  size_t token_position(std::optional<Token> token) const;
private:
  std::string_view input_;
  std::string_view::const_iterator position_;
};


class Parser {
public:
  Parser(Tokenizer&& tokenizer);

  // throws ParseException on invalid input
  ParsedQuery parse();

private:
  std::unique_ptr<Expr> parse_expr();

  uint32_t parse_number(const std::string_view &input) const;

  std::optional<OrderRequirements> parse_order();

  std::unique_ptr<Expr> parse_not();

  std::unique_ptr<Expr> parse_parenthesed();

  std::unique_ptr<Expr> parse_partial_and(std::unique_ptr<Expr>&& left);

  std::unique_ptr<Expr> parse_partial_or(std::unique_ptr<Expr>&& left);

  inline void expect(TokenType type);
  inline bool match(TokenType type);
  [[nodiscard]] inline bool check(TokenType type) const;

  inline void advance();
  size_t not_chain_ = 0;
  std::optional<Token> current_token_;
  std::optional<Token> previous_token_;
  Tokenizer tokenizer_;
};

// utility methods
ParsedQuery parse_input(std::string_view input);

std::string token_type_to_string(TokenType t);

std::string token_to_string(Token t);

}

#endif
