
#include <utility>

#include "../include/ast.hpp"
#include "../include/reverse_index.hpp"

#include <algorithm>
#include <map>
#include <ranges>
using namespace std::string_literals;

namespace rev_index {

ParsedQuery::ParsedQuery(std::unique_ptr<Expr> e, std::optional<OrderRequirements> o) :
    expression(std::move(e)), order(std::move(o)) {};

std::string ParsedQuery::to_string() const {
    return expression->to_string()  + ((order) ? (" " + order->to_string()) : "");
}

std::size_t ParsedQuery::depth() const {
    return expression->depth() + 1;
}

std::size_t ParsedQuery::actual_depth() const {
    return expression->actual_depth() + 1;
}

void OrderRequirements::evaluate_bitset(const RevIndex &index, std::vector<size_t> &input) const {
    std::vector<std::pair<size_t, size_t>> doc_freq;
    doc_freq.reserve(input.size());
    std::string word_input = std::string(word);
    for (const size_t line_id : input) {
        size_t freq = index.get_line_frequency(word_input, line_id);
        if (range && (freq > range->second || freq < range->first)) {
            continue;
        }
        doc_freq.emplace_back(line_id, freq);
    }
    std::ranges::sort(doc_freq, [this](const auto& left, const auto& right) {
        return ascending ? (left.second < right.second) : (left.second > right.second);
    });

    input.resize(0);
    for (const auto &line_id_: doc_freq | std::views::keys) {
        input.push_back(line_id_);
    }
}

void OrderRequirements::evaluate(const RevIndex &index, std::vector<size_t> &input) const {
    std::vector<std::pair<size_t, size_t>> doc_freq;
    doc_freq.reserve(input.size());
    std::string word_input = std::string(word);
    for (const size_t line_id : input) {
        size_t freq = index.get_line_frequency(word_input, line_id);
        if (range) {
            if (freq > range->second || freq < range->first) {
                continue;
            }
        }
        doc_freq.emplace_back(line_id, freq);
    }
    std::ranges::sort(doc_freq, [this](const auto& left, const auto& right) {
        return ascending ? (left.second < right.second) : (left.second > right.second);
    });

    // std::vector<size_t> output;
    // output.reserve(doc_freq.size());
    input.resize(0);
    for (const auto &line_id_: doc_freq | std::views::keys) {
        input.push_back(line_id_);
    }
}


std::string OrderRequirements::to_string() const {
    return ((ascending) ? "ascending "s : "descending "s) + "(" + "\"" + std::string(word) + "\"" + ((range) ? (", " + std::to_string(range->first) + ", " + std::to_string(range->second)) : "") + ")";
}

ExprType NotExpr::get_type() const {
    return ExprType::NOT;
}

NotExpr::NotExpr(size_t not_count, std::unique_ptr<Expr> v) :
    value(std::move(v)), not_count(not_count) {};

std::vector<uint64_t> NotExpr::evaluate_bitset(RevIndex &rev_index) {
    std::vector<uint64_t> result(value->evaluate_bitset(rev_index));
    if ((not_count & 1) == 0) {
        return result;
    }
    for (size_t i = 0; i < rev_index.universum_bitset_.size(); i++) {
        result[i] = rev_index.universum_bitset_[i] & ~result[i];
    }
    // std::ranges::set_difference(rev_index.universum_, value->evaluate_bitset(rev_index), std::back_inserter(result));
    return result;
}


std::string NotExpr::to_string() const {
    std::string not_word = "(not ";
    std::string result;
    result.reserve(not_count * not_word.length());

    for (size_t i = 0; i < not_count; ++i) {
        result += not_word;
    }
    result += value->to_string();
    for (size_t i = 0; i < not_count; ++i) {
        result += ")";
    }
    return result;
}

std::size_t NotExpr::depth() const {
    return value->depth() + not_count;
}

std::size_t NotExpr::actual_depth() const {
    return value->actual_depth() + 1;
}

ExprType AndExpr::get_type() const {
    return ExprType::AND;
}

AndExpr::AndExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) :
    left_(std::move(l)), right_(std::move(r)) {};

std::vector<uint64_t> AndExpr::evaluate_bitset(RevIndex &rev_index) {
    std::vector left(left_->evaluate_bitset(rev_index));
    const std::vector right(right_->evaluate_bitset(rev_index));
    for (size_t i = 0; i < left.size(); i++) {
        left[i] &= i < right.size() ? right[i] : 0;
    }
    return left;
}

std::vector<std::size_t> NotExpr::evaluate(RevIndex &rev_index) {
    std::vector<size_t> result;
    result.reserve(rev_index.universum_.size());
    if ((not_count & 1) == 0) {
        return value->evaluate(rev_index);
    }
    std::ranges::set_difference(rev_index.universum_, value->evaluate(rev_index), std::back_inserter(result));
    return result;
}



std::vector<std::size_t> AndExpr::evaluate(RevIndex &rev_index) {
    std::vector<size_t> result;
    std::vector<size_t> tmp_result;
    result.reserve(rev_index.universum_.size());
    ExprType right_not = right_->get_type();
    ExprType left_not = left_->get_type();
    if (right_not == ExprType::NOT && left_not == ExprType::NOT && (static_cast<NotExpr*>(right_.get())->not_count & 1) != 0 && (static_cast<NotExpr*>(left_.get())->not_count & 1) != 0) {
        const std::vector<size_t> left = static_cast<NotExpr*>(left_.get())->value->evaluate(rev_index);
        // const std::vector<size_t> right = static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index);
        if (left == rev_index.universum_) {
            return {};
        }
        std::ranges::set_union(left, static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index), std::back_inserter(tmp_result));
        std::ranges::set_difference(rev_index.universum_, tmp_result, std::back_inserter(result));
        return result;
    }
    if (right_not == ExprType::NOT && (static_cast<NotExpr*>(right_.get())->not_count & 1) != 0) {
        const std::vector<size_t> left = left_->evaluate(rev_index);
        // const std::vector<size_t> right = static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index);
        if (left.empty()) {
            return {};
        }
        std::ranges::set_difference(left, static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index), std::back_inserter(result));
        return result;
    }
    if (left_not == ExprType::NOT && (static_cast<NotExpr*>(left_.get())->not_count & 1) != 0) {
        // const std::vector<size_t> right = right_->evaluate(rev_index);
        const std::vector<size_t> left = static_cast<NotExpr*>(left_.get())->value->evaluate(rev_index);
        if (left == rev_index.universum_) {
            return {};
        }
        std::ranges::set_difference(right_->evaluate(rev_index), left,std::back_inserter(result));
        return result;
    }
    const std::vector<size_t> left = left_->evaluate(rev_index);
    // const std::vector<size_t> right = right_->evaluate(rev_index);
    if (left.empty()) {
        return {};
    }
    std::ranges::set_intersection(left, right_->evaluate(rev_index),std::back_inserter(result));
    return result;
}


std::string AndExpr::to_string() const {
    return "(" + left_->to_string() + " and " + right_->to_string() + ")";
}

std::size_t AndExpr::depth() const {
    return std::max(left_->depth(), right_->depth()) + 1;;
}

std::size_t AndExpr::actual_depth() const {
    return std::max(left_->depth(), right_->depth()) + 1;;
}

ExprType OrExpr::get_type() const {
    return ExprType::OR;
}

OrExpr::OrExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) :
    left_(std::move(l)), right_(std::move(r)) {};

std::vector<uint64_t> OrExpr::evaluate_bitset(RevIndex &rev_index) {
    std::vector left(left_->evaluate_bitset(rev_index));
    const std::vector right(right_->evaluate_bitset(rev_index));
    for (size_t i = 0; i < left.size(); i++) {
        left[i] |= i < right.size() ? right[i] : 0;
    }
    return left;
}

std::vector<std::size_t> OrExpr::evaluate(RevIndex &rev_index) {
    std::vector<size_t> result;
    std::vector<size_t> tmp_result;
    result.reserve(rev_index.universum_.size());
    ExprType right_not = right_->get_type();
    ExprType left_not = left_->get_type();
    if (right_not == ExprType::NOT && left_not == ExprType::NOT && (static_cast<NotExpr*>(right_.get())->not_count & 1) != 0 && (static_cast<NotExpr*>(left_.get())->not_count & 1) != 0) {
        std::ranges::set_intersection(static_cast<NotExpr*>(left_.get())->value->evaluate(rev_index), static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index),std::back_inserter(tmp_result));
        std::ranges::set_difference(rev_index.universum_, tmp_result, std::back_inserter(result));
        return result;
    }
    if (right_not == ExprType::NOT && (static_cast<NotExpr*>(right_.get())->not_count & 1) != 0) {
        std::ranges::set_difference(static_cast<NotExpr*>(right_.get())->value->evaluate(rev_index),left_->evaluate(rev_index),std::back_inserter(tmp_result));
        std::ranges::set_difference(rev_index.universum_, tmp_result, std::back_inserter(result));
        return result;
    }
    if (left_not == ExprType::NOT && (static_cast<NotExpr*>(left_.get())->not_count & 1) != 0) {
        std::ranges::set_difference(static_cast<NotExpr*>(left_.get())->value->evaluate(rev_index),right_->evaluate(rev_index),std::back_inserter(tmp_result));
        std::ranges::set_difference(rev_index.universum_, tmp_result, std::back_inserter(result));
        return result;
    }
    std::ranges::set_union(left_->evaluate(rev_index), right_->evaluate(rev_index),std::back_inserter(result));
    return result;
}


std::string OrExpr::to_string() const {
    return "(" + left_->to_string() + " or " + right_->to_string() + ")";
}

std::size_t OrExpr::depth() const {
    return std::max(left_->depth(), right_->depth()) + 1;
}

std::size_t OrExpr::actual_depth() const {
    return std::max(left_->depth(), right_->depth()) + 1;
}


ExprType Word::get_type() const {
    return ExprType::WORD;
}

Word::Word(std::string_view v) :
    value(v) {}

std::vector<uint64_t> Word::evaluate_bitset(RevIndex &rev_index) {
    std::vector<uint64_t>& result = rev_index.get_bitset(value);
    // result.reserve(rev_index.universum_.size());
    // rev_index.query_single_word(value, result);
    if (result.empty()) {
        return std::vector<uint64_t>(rev_index.universum_bitset_.size(), 0);
    }
    return result;
}

std::vector<std::size_t> Word::evaluate(RevIndex &rev_index) {
    std::vector<std::size_t> result;
    result.reserve(rev_index.universum_.size());
    rev_index.query_single_word(value, result);
    return result;
}


std::string Word::to_string() const {
    return "\"" + std::string(value) + "\"";
}

std::size_t Word::depth() const {
    return 0;
}

std::size_t Word::actual_depth() const {
    return 0;
}

}
