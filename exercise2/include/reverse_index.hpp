#ifndef REVERSE_INDEX_H
#define REVERSE_INDEX_H

#include <algorithm>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "ast.hpp"


namespace rev_index {

  struct WordInfo {
    std::vector<size_t> line_id_;
    std::vector<size_t> frequency_;
    std::vector<uint64_t> bitset_;

  };

  class RevIndex {
  public:
    RevIndex(std::string_view input);

    void query_single_word(std::string_view word, std::vector<std::size_t>& output);

    void query(const ParsedQuery& query, std::vector<std::size_t>& output);
    size_t get_line_frequency(const std::string& word, size_t line_id) const;
    std::vector<uint64_t>& get_bitset(std::string_view& word);

    std::vector<std::size_t> universum_;
    std::vector<uint64_t> universum_bitset_;
  private:
    void add(const std::string& word, size_t line_id);
    static inline std::string normalize(std::string_view& word);
    static std::vector<size_t> bits_to_lines(const std::vector<uint64_t>& bs);
    std::unordered_map<std::string, WordInfo> reverse_index_;
    // std::unordered_map<std::string, std::pair<std::vector<size_t>, std::unordered_map<std::size_t, std::size_t>>, std::hash<std::string_view>, std::equal_to<>> reverse_index_;
  };

}

#endif
