
#include "../include/reverse_index.hpp"

#include <sstream>


namespace rev_index {

inline void next(std::string_view& input, size_t& pos, char tren_symbol, std::string_view& token) {
    size_t next_symbol = input.find(tren_symbol, pos);
    if (next_symbol == std::string_view::npos) {
        next_symbol = input.size();
    }
    token = input.substr(pos, next_symbol - pos);
    pos = next_symbol + 1;
}

RevIndex::RevIndex(std::string_view input) {
    std::string_view line;
    size_t index = 0;
    std::string_view word;
    size_t pos_line = 0;
    size_t pos_index = 0;
    size_t lines_count = std::ranges::count(input.begin(), input.end(), '\n') + 1;
    universum_.reserve(lines_count);
    universum_bitset_.assign((lines_count + 63) >> 6, ~0ULL);
    if (size_t to_nil = lines_count & 63; to_nil != 0) {
        universum_bitset_.back() = (1ULL << to_nil) - 1;
    }
    while (pos_line <= input.size()) {
        universum_.emplace_back(index);
        next(input, pos_line, '\n', line);
        while (pos_index <= line.size()) {
            next(line, pos_index, ' ', word);
            std::string word_norm = normalize(word);
            add(word_norm, index);
            if (reverse_index_[word_norm].bitset_.size() < universum_bitset_.size()) {
                reverse_index_[word_norm].bitset_.resize(universum_bitset_.size(), 0);
            }
        }
        pos_index = 0;
        if (pos_line - 1 == input.size()) {
            break;
        }
        index++;
    }
}

size_t RevIndex::get_line_frequency(const std::string& word, const size_t line_id) const {
    const auto word_info = reverse_index_.find(word);
    if (word_info == reverse_index_.end()) {
        return 0;
    }

    auto line_ptr = std::ranges::lower_bound(word_info->second.line_id_, line_id);

    if (line_ptr != word_info->second.line_id_.end() && *line_ptr == line_id) {
        return word_info->second.frequency_[std::distance(word_info->second.line_id_.begin(), line_ptr)];
    }
    return 0;
    // auto word_index = reverse_index_.find(word);
    // if (word_index == reverse_index_.end()) {
    //     return 0;
    // }
    // auto line_index = word_index->second.second.find(line_id);
    // if (line_index == word_index->second.second.end()) {
    //     return 0;
    // }
    // return line_index->second;

}

void RevIndex::add(const std::string& word, const size_t line_id) {
    auto& word_info = reverse_index_[word];
    size_t word_index = line_id >> 6;
    if (word_index >= word_info.bitset_.size())
        word_info.bitset_.resize(word_index + 1, 0);
    word_info.bitset_[word_index] |= (1ULL << (line_id & 63));
    if (word_info.line_id_.empty() || word_info.line_id_.back() != line_id) {
        word_info.line_id_.push_back(line_id);
        word_info.frequency_.push_back(1);
        return;
    }
    word_info.frequency_.back()++;
}

std::vector<uint64_t>& RevIndex::get_bitset(std::string_view& word) {
    return reverse_index_[normalize(word)].bitset_;
}

void RevIndex::query_single_word(std::string_view word, std::vector<std::size_t>& output) {
    output = reverse_index_[normalize(word)].line_id_;
    // result.reserve(rev_index.universum_.size());
    // rev_index.query_single_word(value, result);
}

std::vector<size_t> RevIndex::bits_to_lines(const std::vector<uint64_t>& bitvector) {
    std::vector<size_t> result;
    size_t total_bits = 0;
    for (uint64_t w : bitvector) total_bits += __builtin_popcountll(w);
    result.reserve(total_bits);
    for (size_t i = 0; i < bitvector.size(); i++) {
        uint64_t w = bitvector[i];
        while (w) {
            const int bit = __builtin_ctzll(w);
            result.push_back((i << 6) + bit);
            w &= w - 1;
        }
    }
    return result;
}

void RevIndex::query(const ParsedQuery& query, std::vector<std::size_t>& output) {
    if (query.actual_depth() <= 3) {
        output = query.expression->evaluate(*this);
        if (query.order) {
            query.order->evaluate(*this, output);
        }
        return;
    }
    output = bits_to_lines(query.expression->evaluate_bitset(*this));
    if (query.order) {
        query.order->evaluate_bitset(*this, output);
    }
}

inline std::string RevIndex::normalize(std::string_view& word) {
    // if (word.empty()) return std::string(word);
    //
    // while (!word.empty() && std::ispunct(static_cast<unsigned char>(word.front()))) word.remove_prefix(1);
    //
    // while (!word.empty() && std::ispunct(static_cast<unsigned char>(word.back()))) word.remove_suffix(1);
    // std::string result;
    // result.reserve(word.size());
    // for (char c : word) {
    //     result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    // }
    // return result;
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

}
