#ifndef QUERY_GENERATOR_HPP
#define QUERY_GENERATOR_HPP

#include <iostream>
#include <cstddef>
#include <exception>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../include/parser_definitions.hpp"
#include "../include/parser.hpp"
#include "../include/ast.hpp"

class ValidationError : public std::exception {
  const std::string message;

  ValidationError(std::string w) : message(w){}

  const char* what() const noexcept override{
    return message.c_str();
  
  }
};

struct TemplateNode{
  virtual ~TemplateNode() = default;
};


struct TemplateWord : public TemplateNode{
  TemplateWord(){}

  std::string_view last_used_word() const {
    if (last_used_word_.empty()) {
      std::cerr << "Error: word was not recorded for checking!" << std::endl;
      std::abort();
    }
    return last_used_word_;
  }
  
  void set_last_used(std::string_view value) {
    last_used_word_ = value;
  }

private:
  std::string_view last_used_word_;
};

struct TemplateAnd : public TemplateNode{
  std::unique_ptr<TemplateNode> left;
  std::unique_ptr<TemplateNode> right;
  TemplateAnd(std::unique_ptr<TemplateNode> l, std::unique_ptr<TemplateNode> r) : left(std::move(l)), right(std::move(r)){} 
};

struct TemplateOr : public TemplateNode{ 
  std::unique_ptr<TemplateNode> left;
  std::unique_ptr<TemplateNode> right;
  TemplateOr(std::unique_ptr<TemplateNode> l, std::unique_ptr<TemplateNode> r) : left(std::move(l)), right(std::move(r)){} 
};

struct TemplateNot : public TemplateNode{
  std::unique_ptr<TemplateNode> inner;
  TemplateNot(std::unique_ptr<TemplateNode> i) : inner(std::move(i)) {}
};

struct TemplateOrder {
  bool ascending;
  TemplateWord word;
  std::optional<std::pair<uint32_t, uint32_t>> range;
};

class ExprTemplateBuilder{
public:
  ExprTemplateBuilder and_(ExprTemplateBuilder&& right);
  ExprTemplateBuilder or_(ExprTemplateBuilder&& right);
  ExprTemplateBuilder not_();
  static ExprTemplateBuilder temp_word();
  std::unique_ptr<TemplateNode> build();
private:
  std::unique_ptr<TemplateNode> node;
  
  ExprTemplateBuilder(std::unique_ptr<TemplateNode> n) : node(std::move(n)){}
  
    
};

class QueryGenerator{
public:
  QueryGenerator(std::string_view inp);

  void reset();
  std::string generate_query(TemplateNode *temp, TemplateOrder* ord, bool with_order, bool record_words);
  std::string generate_order(TemplateOrder* ord);
  std::string_view pick_random_word(std::size_t top_n = std::numeric_limits<std::size_t>::max());
  bool validate_sample(const TemplateNode *temp, const TemplateOrder* ord, const std::string& query, std::vector<std::size_t> lines) const;
  std::unique_ptr<TemplateNode> generate_random_expression(std::size_t depth);
  void prefer_frequent_words();

private:
    std::string_view input;
    std::vector<std::vector<std::string>> lines;
    std::vector<std::string> words;
    std::mt19937 rng;
    std::uniform_int_distribution<std::size_t> dist;
    bool use_frequent_words = false;

    std::string normalize_word(std::string_view word) const;
    void process_input();
    void process_line(std::string_view line, std::size_t line_num, std::unordered_map<std::string, std::size_t>& word_map);
    std::string generate_expression(TemplateNode *temp, bool record_words);
    bool validate_order(const std::vector<std::size_t>& lines, const TemplateWord& order_word, bool ascending) const;
    bool validate_line(const TemplateNode *temp, const TemplateOrder* ord, std::size_t l) const;
    bool validate_expression(const TemplateNode *temp, std::size_t line) const;
};

#endif
