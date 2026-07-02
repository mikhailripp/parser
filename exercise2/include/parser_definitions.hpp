#ifndef PARSER_DEFINITIONS_H
#define PARSER_DEFINITIONS_H

#include <cstddef>
#include <string>
#include <string_view>


namespace rev_index {

struct ParseException : public std::exception {
    inline const char *what() const throw() override { return message.c_str(); }

    inline ParseException(const std::string& msg, std::size_t pos) :
        message(msg + "\n(input position: " + std::to_string(pos) + ")"), position(pos) {}

    std::string message;
    std::size_t position;
};

enum class TokenType {
    NOT,              // not
    AND,              // and
    OR,               // or
    LEFT_PAREN,       // (
    RIGHT_PAREN,      // )
    WORD,             // "[a-z][A-Z]+"
    ORDER_SPECIFIER,  // ascending/descending
    COMMA,            // ,
    NUMBER,           // [0-9]+
    INVALID           // anything that doesn't match one of the other types
};

struct Token {
    std::string_view value;
    TokenType type;
};

class ASTNode {
public:
    virtual std::string to_string() const = 0;
    virtual std::size_t depth() const = 0;
};

}

#endif
