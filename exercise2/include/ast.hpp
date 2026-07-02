#ifndef AST_H
#define AST_H

#include <memory>
#include <optional>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <set>

#include "parser_definitions.hpp"


namespace rev_index {
class RevIndex;
enum class ExprType {
    WORD,
    NOT,
    AND,
    OR
};

class Expr: public ASTNode {
    // allows to define additonal methods that are common to all expressions

  public:
    [[nodiscard]] virtual ExprType get_type() const = 0;
    virtual std::vector<uint64_t> evaluate_bitset(RevIndex& index) = 0;
    virtual std::vector<size_t> evaluate(RevIndex& index) = 0;
    [[nodiscard]] virtual std::size_t actual_depth() const = 0;
    virtual ~Expr() = default;
};

struct OrderRequirements {
    [[nodiscard]] std::string to_string() const;
    void evaluate_bitset(const RevIndex &index, std::vector<size_t> &input) const;
    void evaluate(const RevIndex &index, std::vector<size_t> &input) const;
    bool ascending;
    std::string_view word;
    std::optional<std::pair<uint32_t, uint32_t>> range;
};

struct ParsedQuery final : public ASTNode {
    ParsedQuery(std::unique_ptr<Expr> e, std::optional<OrderRequirements> o);
    [[nodiscard]] std::string to_string() const override;
    [[nodiscard]] std::size_t depth() const override;
    [[nodiscard]] std::size_t actual_depth() const;

    std::unique_ptr<Expr> expression;
    std::optional<OrderRequirements> order;
    // virtual ~ParsedQuery() = default;
};


struct NotExpr: public Expr {
    [[nodiscard]] ExprType get_type() const override;
    std::vector<uint64_t> evaluate_bitset(RevIndex &index) override;
    std::vector<size_t> evaluate(RevIndex& index) override;
    NotExpr(size_t not_count, std::unique_ptr<Expr> v);
    ~NotExpr() override = default;
    [[nodiscard]] std::string to_string() const override;
    [[nodiscard]] std::size_t depth() const override;
    [[nodiscard]] std::size_t actual_depth() const override;

    std::unique_ptr<Expr> value;
    size_t not_count;
};

struct AndExpr: public Expr {
    [[nodiscard]] ExprType get_type() const override;
    std::vector<uint64_t> evaluate_bitset(RevIndex &index) override;
    std::vector<size_t> evaluate(RevIndex& index) override;
    AndExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    ~AndExpr() override = default;
    [[nodiscard]] std::string to_string() const override;
    [[nodiscard]] std::size_t depth() const override;
    [[nodiscard]] std::size_t actual_depth() const override;

    std::unique_ptr<Expr> left_;
    std::unique_ptr<Expr> right_;
};

struct OrExpr: public Expr {
    [[nodiscard]] ExprType get_type() const override;
    std::vector<uint64_t> evaluate_bitset(RevIndex &index) override;
    std::vector<size_t> evaluate(RevIndex& index) override;
    OrExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    ~OrExpr() override = default;
    [[nodiscard]] std::string to_string() const override;
    [[nodiscard]] std::size_t depth() const override;
    [[nodiscard]] std::size_t actual_depth() const override;

    std::unique_ptr<Expr> left_;
    std::unique_ptr<Expr> right_;
};

struct Word: public Expr {
    [[nodiscard]] ExprType get_type() const override;
    std::vector<uint64_t> evaluate_bitset(RevIndex &index) override;
    std::vector<size_t> evaluate(RevIndex& index) override;
    Word(std::string_view v);
    ~Word() override = default;
    [[nodiscard]] std::string to_string() const override;
    [[nodiscard]] std::size_t depth() const override;
    [[nodiscard]] std::size_t actual_depth() const override;

    std::string_view value;
};

}

#endif
