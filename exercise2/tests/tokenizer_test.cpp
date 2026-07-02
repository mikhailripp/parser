#include <gtest/gtest.h>
#include <string>

#include "parser.hpp"
#include "parser_definitions.hpp"

TEST(tokenizer_test, empty_input) {
    rev_index::Tokenizer t("");
    EXPECT_FALSE(t.next_token());
}

TEST(tokenizer_test, single_tokens) {
    rev_index::Tokenizer t("not");
    rev_index::Token nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NOT);
    EXPECT_EQ(nt.value, "not");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("and");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::AND);
    EXPECT_EQ(nt.value, "and");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("or");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::OR);
    EXPECT_EQ(nt.value, "or");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("(");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::LEFT_PAREN);
    EXPECT_EQ(nt.value, "(");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer(")");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::RIGHT_PAREN);
    EXPECT_EQ(nt.value, ")");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("\"someword\"");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "someword");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("ascending");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::ORDER_SPECIFIER);
    EXPECT_EQ(nt.value, "ascending");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("descending");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::ORDER_SPECIFIER);
    EXPECT_EQ(nt.value, "descending");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer(",");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::COMMA);
    EXPECT_EQ(nt.value, ",");
    EXPECT_FALSE(t.next_token());

    t  = rev_index::Tokenizer("42");
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NUMBER);
    EXPECT_EQ(nt.value, "42");
    EXPECT_FALSE(t.next_token());
}

TEST(tokenizer_test, expression) {
    std::string test {"\"a\" and (\"b\" or not \"c\")"};
    rev_index::Tokenizer t {test};
    rev_index::Token nt;

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "a");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::AND);
    EXPECT_EQ(nt.value, "and");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::LEFT_PAREN);
    EXPECT_EQ(nt.value, "(");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "b");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::OR);
    EXPECT_EQ(nt.value, "or");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NOT);
    EXPECT_EQ(nt.value, "not");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "c");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::RIGHT_PAREN);
    EXPECT_EQ(nt.value, ")");

    EXPECT_FALSE(t.next_token());
}

TEST(tokenizer_test, order) {
    std::string test {"ascending(\"word\", 0, 101010)"};
    rev_index::Tokenizer t {test};
    rev_index::Token nt;

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::ORDER_SPECIFIER);
    EXPECT_EQ(nt.value, "ascending");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::LEFT_PAREN);
    EXPECT_EQ(nt.value, "(");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "word");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::COMMA);
    EXPECT_EQ(nt.value, ",");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NUMBER);
    EXPECT_EQ(nt.value, "0");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::COMMA);
    EXPECT_EQ(nt.value, ",");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NUMBER);
    EXPECT_EQ(nt.value, "101010");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::RIGHT_PAREN);
    EXPECT_EQ(nt.value, ")");

    EXPECT_FALSE(t.next_token());
}

TEST(tokenizer_test, valid_token_stream) {
    std::string test {"not and (or) \"someword\" \"otherword\"ascending descending,42"};
    rev_index::Tokenizer t {test};
    rev_index::Token nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NOT);
    EXPECT_EQ(nt.value, "not");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::AND);
    EXPECT_EQ(nt.value, "and");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::LEFT_PAREN);
    EXPECT_EQ(nt.value, "(");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::OR);
    EXPECT_EQ(nt.value, "or");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::RIGHT_PAREN);
    EXPECT_EQ(nt.value, ")");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "someword");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "otherword");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::ORDER_SPECIFIER);
    EXPECT_EQ(nt.value, "ascending");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::ORDER_SPECIFIER);
    EXPECT_EQ(nt.value, "descending");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::COMMA);
    EXPECT_EQ(nt.value, ",");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::NUMBER);
    EXPECT_EQ(nt.value, "42");
    EXPECT_FALSE(t.next_token());
}


TEST(tokenizer_test, weird_words) {
    std::string test {"\"\" \"not\" \"and\" \"or\" \"ascending\" \"descending\" \"ALLCAPS\""};
    rev_index::Tokenizer t {test};
    rev_index::Token nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::INVALID);

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "not");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "and");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "or");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "ascending");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "descending");

    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::WORD);
    EXPECT_EQ(nt.value, "ALLCAPS");
}

TEST(tokenizer_test, invalid_tokens) {
    rev_index::Tokenizer t {"\"some word\""};
    EXPECT_EQ(t.next_token().value().type, rev_index::TokenType::INVALID);

    t  = rev_index::Tokenizer {"\"123\""};
    EXPECT_EQ(t.next_token().value().type, rev_index::TokenType::INVALID);

    t  = rev_index::Tokenizer {"\"unclosed"};
    EXPECT_EQ(t.next_token().value().type, rev_index::TokenType::INVALID);

    rev_index::Token nt;
    t  = rev_index::Tokenizer {"{"};
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::INVALID);
    EXPECT_EQ(nt.value, "{");

    t  = rev_index::Tokenizer {"input"};
    nt = t.next_token().value();
    EXPECT_EQ(nt.type, rev_index::TokenType::INVALID);
    EXPECT_EQ(nt.value, "input");
}
