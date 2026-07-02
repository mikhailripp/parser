
#include "../include/parser.hpp"
#include <set>
#include <charconv>


namespace rev_index {

// constexpr size_t hash_word(const std::string_view word) {
//     uint32_t hash = 0x811c9dc5;
//     for (const char c : word) {
//         hash ^= static_cast<uint8_t>(c);
//         hash *= 0x01000193;
//     }
//     return hash;
// }

Tokenizer::Tokenizer(std::string_view input) :
    input_(input), position_(input.cbegin()) {}

std::optional<Token> Tokenizer::next_token() {
    auto return_token = Token{this->input_, TokenType::INVALID};
    std::string_view::const_iterator word_start;
    while (position_ != input_.end() && *position_ == ' ') {
        position_++;
    }
    if (position_ == input_.end()) {
        return std::nullopt;
    }
    switch (*position_) {
        case '(':
            return_token = Token{std::string_view(position_, 1), TokenType::LEFT_PAREN};
            position_++;
            break;
        case ')':
            return_token =  Token{std::string_view(position_, 1), TokenType::RIGHT_PAREN};
            position_++;
            break;
        case ',':
            return_token = Token{std::string_view(position_, 1), TokenType::COMMA};
            position_++;
            break;
        case '"':
            position_++;
            word_start = position_;
            while (position_ != input_.end() && *position_ != '"' ) {
                if (!isalpha(*position_)) {
                    position_++;
                    return Token{std::string_view(word_start, position_), TokenType::INVALID};
                }
                position_++;
            }
            if (position_ == input_.end() || (position_ - word_start) == 0) {
                position_++;
                return Token{std::string_view(word_start, position_), TokenType::INVALID};
            }
            return_token = Token{std::string_view(word_start, position_), TokenType::WORD};
            position_++;
            break;
        default:
            word_start = position_;
            if (isdigit(*position_)) {
                while (position_ != input_.end() && *position_ != ' ' && *position_ != ',' && *position_ != '(' && *position_ != ')') {
                    if (!isdigit(*position_)) {
                        position_++;
                        return Token{std::string_view(word_start, position_), TokenType::INVALID};
                    }
                    position_++;
                }
                return_token = Token{std::string_view(word_start, position_), TokenType::NUMBER};
            } else if (isalpha(*position_)) {
                while (position_ != input_.end() && *position_ != ' ' && *position_ != ',' && *position_ != '(' && *position_ != ')') {
                    if (!isalpha(*position_)) {
                        position_++;
                        return Token{std::string_view(word_start, position_), TokenType::INVALID};
                    }
                    position_++;
                }
                std::string_view word(word_start, position_);
                // switch (hash_word(word)) {
                //     case hash_word("and") :
                //         return_token = Token{word, TokenType::AND};
                //     case hash_word("or") :
                //         return_token = Token{word, TokenType::OR};
                //     case hash_word("not") :
                //         return_token = Token{word, TokenType::NOT};
                //     case hash_word("ascending") :
                //         return_token = Token{word, TokenType::ORDER_SPECIFIER};
                //     case hash_word("descending") :
                //         return_token = Token{word, TokenType::ORDER_SPECIFIER};
                //     default:
                //         return_token = Token{std::string_view(word_start, position_), TokenType::INVALID};
                // }
                if (word == "and") {
                    return_token = Token{word, TokenType::AND};
                } else if (word == "or") {
                    return_token = Token{word, TokenType::OR};
                } else if (word == "not") {
                    return_token = Token{word, TokenType::NOT};
                } else if (word == "ascending" || word == "descending") {
                    return_token = Token{word, TokenType::ORDER_SPECIFIER};
                } else {
                    return Token{std::string_view(word_start, position_), TokenType::INVALID};
                }
            }
    }
    return return_token;
}

size_t Tokenizer::token_position(std::optional<Token> token) const {
    if (token) {
        return token->value.cbegin() - input_.begin();
    }
    return position_ - input_.begin();
}


Parser::Parser(Tokenizer&& tokenizer):
    current_token_(), previous_token_(), tokenizer_(tokenizer) {}

ParsedQuery Parser::parse() {;
    advance();
    return ParsedQuery{parse_expr(), parse_order()};
}

std::unique_ptr<Expr> Parser::parse_expr() {
    std::unique_ptr<Expr> ptr_expr = parse_not();
    if (check(TokenType::AND)) {
        return parse_partial_and(std::move(ptr_expr));
    }
    if (check(TokenType::OR)) {
        return parse_partial_or(std::move(ptr_expr));
    }
    return ptr_expr;
}

uint32_t Parser::parse_number(const std::string_view& number_str) const {
    uint32_t result = 0;
    if (auto [ptr, errc] = std::from_chars(number_str.data(), number_str.data() + number_str.size(), result); errc == std::errc::result_out_of_range) {
        throw ParseException("Numerical overflow", tokenizer_.token_position(previous_token_));
    }
    return result;
}

std::optional<OrderRequirements> Parser::parse_order() {
    if (!match(TokenType::ORDER_SPECIFIER)) {
        return std::nullopt;
    }
    OrderRequirements order;
    order.ascending = previous_token_->value == "ascending";
    expect(TokenType::LEFT_PAREN);
    if (!match(TokenType::WORD)) {
        throw ParseException("Expected ordering", tokenizer_.token_position(previous_token_));
    }
    order.word = previous_token_->value;
    if (match(TokenType::COMMA)) {
        if (!match(TokenType::NUMBER)) {
            throw ParseException("Expected min range", tokenizer_.token_position(previous_token_));
        }
        uint32_t first_num = parse_number(previous_token_->value);
        expect(TokenType::COMMA);
        if (!match(TokenType::NUMBER)) {
            throw ParseException("Expected max range", tokenizer_.token_position(previous_token_));
        }
        uint32_t second_num = parse_number(previous_token_->value);
        order.range = std::make_pair(first_num, second_num);
    }
    return order;
}

std::unique_ptr<Expr> Parser::parse_not() {
    if (match(TokenType::NOT)) {
        // if (check(TokenType::NOT)) {
        //     advance();
        //     return parse_expr();
        // }¢
        if (check(TokenType::NOT)) {
            not_chain_++;
            return parse_not();
        }
        auto result = std::make_unique<NotExpr>(++not_chain_, nullptr);
        result->value = parse_not();
        return result;
    }
    not_chain_ = 0;
    return parse_parenthesed();
}

std::unique_ptr<Expr> Parser::parse_parenthesed() {
    if (match(TokenType::WORD)) {
        return std::make_unique<Word>(previous_token_->value);
    }
    expect(TokenType::LEFT_PAREN);
    std::unique_ptr<Expr> ptr_expr = parse_expr();
    expect(TokenType::RIGHT_PAREN);
    return ptr_expr;
}

std::unique_ptr<Expr> Parser::parse_partial_and(std::unique_ptr<Expr>&& left) {
    std::unique_ptr<Expr> ptr_expr_left = std::move(left);
    while (match(TokenType::AND)) {
        std::unique_ptr<Expr> ptr_expr = parse_not();
        ptr_expr_left = std::make_unique<AndExpr>(std::move(ptr_expr_left), std::move(ptr_expr));
        if (check(TokenType::OR)) {
            throw ParseException("Ambiguous query 'and' and 'or' requires parentheses", tokenizer_.token_position(current_token_));
        }
    }
    return ptr_expr_left;
}

std::unique_ptr<Expr> Parser::parse_partial_or(std::unique_ptr<Expr>&& left) {
    std::unique_ptr<Expr> ptr_expr_left = std::move(left);
    while (match(TokenType::OR)) {
        std::unique_ptr<Expr> ptr_expr = parse_not();
        ptr_expr_left = std::make_unique<OrExpr>(std::move(ptr_expr_left), std::move(ptr_expr));
        if (check(TokenType::AND)) {
            throw ParseException("Ambiguous query 'and' and 'or' requires parentheses", tokenizer_.token_position(current_token_));
        }
    }
    return ptr_expr_left;
}

bool Parser::check(TokenType type) const {
    if (!current_token_) return false;
    if (current_token_->type == TokenType::INVALID) throw ParseException("Expected valid token", tokenizer_.token_position(current_token_));
    return current_token_->type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        previous_token_ = current_token_;
        advance();
        return true;
    }
    return false;
}

void Parser::expect(TokenType type) {
    if (!current_token_ || current_token_->type != type) {
        size_t position = tokenizer_.token_position(current_token_);
        throw ParseException(
            "Parsing error: expected " + token_type_to_string(type) +
            ", but got: " + (current_token_ ? token_to_string(current_token_.value()) : "(end of input)"),
            position);
    }
    previous_token_ = current_token_;
    advance();
}

void Parser::advance() {
    current_token_ = tokenizer_.next_token();
}


ParsedQuery parse_input(std::string_view input) {
    Tokenizer tokenizer(input);
    return Parser(std::move(tokenizer)).parse();
}

std::string token_type_to_string(TokenType t) {
    switch (t) {
        case TokenType::NOT: return "not";
        case TokenType::AND: return "and";
        case TokenType::OR: return "or";
        case TokenType::LEFT_PAREN: return "left_paren";
        case TokenType::RIGHT_PAREN: return "right_paren";
        case TokenType::WORD: return "word";
        case TokenType::ORDER_SPECIFIER: return "order_specifier";
        case TokenType::COMMA: return "comma";
        case TokenType::NUMBER: return "number";
        case TokenType::INVALID: return "invalid";
        default: return "Unknown Token";
    }
}

std::string token_to_string(Token t) {
    return "{" + token_type_to_string(t.type) + ", \"" + std::string(t.value) + "\"}";
}

}
