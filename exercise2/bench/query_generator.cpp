#include "query_generator.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

ExprTemplateBuilder ExprTemplateBuilder::and_(ExprTemplateBuilder&& right){
  return ExprTemplateBuilder(std::make_unique<TemplateAnd>(std::move(node), std::move(right.node)));
}

ExprTemplateBuilder ExprTemplateBuilder::or_(ExprTemplateBuilder&& right){
  return ExprTemplateBuilder(std::make_unique<TemplateOr>(std::move(node), std::move(right.node)));
}

ExprTemplateBuilder ExprTemplateBuilder::not_(){
  return ExprTemplateBuilder(std::make_unique<TemplateNot>(std::move(node)));
}

ExprTemplateBuilder ExprTemplateBuilder::temp_word(){
  return ExprTemplateBuilder(std::make_unique<TemplateWord>());
}

std::unique_ptr<TemplateNode> ExprTemplateBuilder::build(){
  return std::move(node);
}

// fixed seed for rng
QueryGenerator::QueryGenerator(std::string_view inp) : input(inp), rng(42) {
    process_input();
}

void QueryGenerator::reset() {
    rng = std::mt19937{42};
}

std::string QueryGenerator::generate_query(TemplateNode *temp, TemplateOrder* ord, bool with_order, bool record_words) {
  auto expr = generate_expression(temp, record_words);
  if (with_order) {
    expr += " ";
    expr += generate_order(record_words ? ord : nullptr);
  }
  return expr;
}

std::string QueryGenerator::generate_order(TemplateOrder* ord) {
    // Should be reasonable on our input
    std::uniform_int_distribution<std::uint32_t> range_distribution(0,3);
    std::uniform_int_distribution<int> d(0,1);
    bool ascending = static_cast<bool>(d(rng));
    std::optional<std::pair<size_t, size_t>> range;

    if(d(rng)) {
        std::uint32_t f = range_distribution(rng);
        std::uint32_t s = range_distribution(rng);
        range = std::pair<uint32_t, uint32_t>(std::min(f,s), std::max(f,s));
    }
    auto word = pick_random_word();

    std::string res = ascending ? " ascending " : " descending ";
    res += "(\"" + std::string{word} + "\"";
    if (range) res += ", " + std::to_string(range->first) + ", " + std::to_string(range->second);

    res += ")";

    if (ord) {
        ord->word.set_last_used(word);
        ord->ascending = ascending;
        ord->range = range;
    }

    return res;
}

// generate a vector containing the normalized words of each line and a list of all words (also normalized)
void QueryGenerator::process_input() {
    std::unordered_map<std::string, std::size_t> word_map{};
    std::size_t current_line = 0;
     
    std::size_t line_start = 0;
    for (size_t i = 0; i <= input.size(); ++i) {
        if (i == input.size() || input[i] == '\n') {
            lines.push_back(std::vector<std::string>{});
            process_line(input.substr(line_start, i - line_start), current_line++, word_map);
            line_start = i + 1;
        }
    }

    std::vector<std::pair<std::string, std::size_t>> word_occ{word_map.begin(), word_map.end()}; 
    std::sort(word_occ.begin(), word_occ.end(), [](const auto& a, const auto& b) {return a.second > b.second;});
    for(auto &p : word_occ){
        words.push_back(p.first);
    }
}

  
bool QueryGenerator::validate_line(const TemplateNode *temp, const TemplateOrder* ord, std::size_t l) const {
    bool range_valid = true;
    if (ord && ord->range) {
        auto [min, max] = ord->range.value();
        std::size_t wc = 0;
        for (auto &w : lines[l]){
            if (w == ord->word.last_used_word()){
                wc++;
            }
        }

        range_valid = min <= wc && wc <= max;
    }
    return range_valid && validate_expression(temp, l);
}


bool QueryGenerator::validate_expression(const TemplateNode *temp, std::size_t line) const {
    if(auto *not_expr = dynamic_cast<const TemplateNot *>(temp)){
        return ! validate_expression(not_expr->inner.get(), line);
    } else if(auto *and_expr = dynamic_cast<const TemplateAnd *>(temp)){
        return validate_expression(and_expr->left.get(), line) && validate_expression(and_expr->right.get(), line);
    } else if(auto *or_expr = dynamic_cast<const TemplateOr *>(temp)){
        return validate_expression(or_expr->left.get(), line) || validate_expression(or_expr->right.get(), line);
    } else if(auto *word = dynamic_cast<const TemplateWord *>(temp)){
        const auto& last_used = word->last_used_word();
        for(auto &w : lines[line]){
            if(w == last_used) {
                return true;
            }
        }
        return false;
    }
    return false;
}

std::size_t count_words(const std::vector<std::string>& words, std::string_view word){
    std::size_t count = 0;
    for(auto &w : words){
        if(w == word){
            count++;
        }
    }
    return count;
}

bool QueryGenerator::validate_order(const std::vector<std::size_t>& sample_lines, const TemplateWord& order_word, bool ascending) const{
    // unsigned integers can be a pain sometimes ...
    if(sample_lines.empty()){
        return true;
    }
    for(std::size_t i = 0; i < sample_lines.size() - 1; i++){
        std::size_t first = count_words(lines[sample_lines[i]], order_word.last_used_word());
        std::size_t second = count_words(lines[sample_lines[i + 1]], order_word.last_used_word());

        if(ascending && first > second){
            std::cerr << "Failed " << "ascending(\"" << order_word.last_used_word() << "\"" << ") " << "order requirement in the following lines:" << std::endl;
            for(auto &w : lines[sample_lines[i]]){
                std::cerr << w << " ";
            }
            std::cerr << std::endl;
            for(auto &w : lines[sample_lines[i + 1]]){
                std::cerr << w << " ";
            }
            std::cerr << std::endl;
            return false;
        }

        if(!ascending && first < second){
            std::cerr << "Failed " << "descending(\"" << order_word.last_used_word() << "\"" << ") " << "order requirement in the following lines:" << std::endl;
            for(auto &w : lines[sample_lines[i]]){
                std::cerr << w << " ";
            }
            std::cerr << std::endl;
            for(auto &w : lines[sample_lines[i + 1]]){
                std::cerr << w << " ";
            }
            std::cerr << std::endl;
            return false;
        }
    }

    return true;
}

bool QueryGenerator::validate_sample(const TemplateNode *temp, const TemplateOrder* ord, const std::string& query, std::vector<std::size_t> to_validate) const{
    if(ord){
        if(!validate_order(to_validate, ord->word, ord->ascending)){
            return false;
        }
    }

    std::sort(to_validate.begin(), to_validate.end());
    std::size_t offset = 0;
    for(std::size_t validate_l = 0; validate_l < lines.size(); validate_l++){
        if(offset < to_validate.size() && validate_l == to_validate[offset]){
            if(!validate_line(temp, ord, validate_l)){
                std::cerr << "Your output includes a line that does not match the query!" << std::endl;
                std::cerr << "Query: " << query << std::endl;
                std::cerr << "Line #" << validate_l << std::endl;
                for(auto& w : lines[validate_l]){
                    std::cerr << w << " ";
                }
                std::cerr << std::endl;
                return false;
            }
            offset++;
        } else {
            if(validate_line(temp, ord, validate_l)){
                std::cerr << "Your output misses a line that matches the query!" << std::endl;
                std::cerr << "Query: " << query << std::endl;
                std::cerr << "Line #" << validate_l << std::endl;
                for(auto& w : lines[validate_l]){
                    std::cerr << w << " ";
                }
                std::cerr << std::endl;

                return false;
            }
        }
    }
    return true;
}

void QueryGenerator::process_line(std::string_view line, std::size_t line_num, std::unordered_map<std::string, std::size_t>& word_map){
  std::size_t word_start = 0;
  for (size_t i = 0; i <= line.size(); ++i) {
    if (i == line.size() || std::isspace(static_cast<unsigned char>(line[i]))) {
        if (i > word_start) {
            auto nw = normalize_word(line.substr(word_start, i - word_start));
            if(!nw.empty()) {
                lines[line_num].push_back(nw);
                word_map[nw]++;
            }
        }
        word_start = i + 1;
    }
  }
}

std::string QueryGenerator::normalize_word(std::string_view word) const {
    if (word.empty()) return std::string(word);

    size_t start = 0;
    while (start < word.size() && std::ispunct(static_cast<unsigned char>(word[start]))) {
        start++;
    }
    size_t end = word.size();
    while (end > start && std::ispunct(static_cast<unsigned char>(word[end - 1]))) { end--; }
    std::string res(word.substr(start, end - start));

    for (char &c : res) { c = std::tolower(static_cast<unsigned char>(c)); }
    return res;
}

// default top_n is std::size_t max
std::string_view QueryGenerator::pick_random_word(std::size_t top_n) {
    // if you pass 0 the words will be selected from all words
    if (use_frequent_words) {
        std::uniform_int_distribution<std::size_t> dist{0, 1};
        if (dist(rng) != 1) {
            top_n = 25;
        }
    }
    std::uniform_int_distribution<std::size_t> dist{0, std::min(top_n - 1, words.size() - 1)};
    return std::string_view(words[dist(rng)]);
}

std::string QueryGenerator::generate_expression(TemplateNode *temp, bool record_words) {
  if (auto *not_expr = dynamic_cast<TemplateNot *>(temp)){
    return "not " + generate_expression(not_expr->inner.get(), record_words);
  } else if (auto and_expr = dynamic_cast<TemplateAnd *>(temp)){
    return "(" + generate_expression(and_expr->left.get(), record_words) + " and " + generate_expression(and_expr->right.get(), record_words) + ")";
  } else if (auto or_expr = dynamic_cast<TemplateOr *>(temp)){
    return "(" + generate_expression(or_expr->left.get(), record_words) + " or " + generate_expression(or_expr->right.get(), record_words) + ")";
  } else if (auto word_expr = dynamic_cast<TemplateWord *>(temp)){
    auto word = pick_random_word();
    if (record_words) {
        word_expr->set_last_used(word);
    }
    return "\"" + std::string{word} + "\"";
  }

  return {};
}
 
std::unique_ptr<TemplateNode> QueryGenerator::generate_random_expression(std::size_t depth){
    if(depth <= 1) {
        return std::make_unique<TemplateWord>();
    }
    
    std::uniform_int_distribution<int> operation(0,2);
    switch (operation(rng)) {
        case 0:
            return std::make_unique<TemplateNot>(generate_random_expression(depth - 1));
        case 1:
            return std::make_unique<TemplateAnd>(generate_random_expression(depth - 1), generate_random_expression(depth - 1));
        case 2:
            return std::make_unique<TemplateOr>(generate_random_expression(depth - 1), generate_random_expression(depth - 1));
        default:
            // should not happen
            return {};
    }
}

void QueryGenerator::prefer_frequent_words() {
    use_frequent_words = true;
}
