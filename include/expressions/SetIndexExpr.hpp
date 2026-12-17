

#ifndef EXPRESSIONS_SETINDEXEXPR_HPP
#define EXPRESSIONS_SETINDEXEXPR_HPP

// kroma
#include <expressions/Expr.hpp>

/**
 * @class SetIndexExpr
 * @brief Assignment to a list element: `target[index] = value`.
 *
 * Evaluates `target`, then `index`, then `value`, stores the value and yields it.
 */
class SetIndexExpr : public Expr
{
public:
    SetIndexExpr(std::unique_ptr<Expr> target,
                 std::unique_ptr<Expr> index,
                 std::unique_ptr<Expr> value,
                 const Token &equalTok)
        : equalTok_(equalTok),
          index_(std::move(index)),
          target_(std::move(target)),
          value_(std::move(value)) {}

    std::string accept(const ExprVisitor &visitor) const override;
    Value accept(InterpreterVisitor &visitor) const override;

    const Expr *index() const;
    const Expr *target() const;
    const Token &token() const;
    const Expr *value() const;

private:
    Token equalTok_;               ///< Token `=` (for diagnostics).
    std::unique_ptr<Expr> index_;  ///< Index expression.
    std::unique_ptr<Expr> target_; ///< Expression that evaluates to the list.
    std::unique_ptr<Expr> value_;  ///< Expression whose result is stored.
};

inline std::string SetIndexExpr::accept(const ExprVisitor &visitor) const { return visitor.visit(*this); }
inline Value SetIndexExpr::accept(InterpreterVisitor &visitor) const { return visitor.visitSetIndexExpr(*this); }
inline const Expr *SetIndexExpr::index() const { return index_.get(); }
inline const Expr *SetIndexExpr::target() const { return target_.get(); }
inline const Token &SetIndexExpr::token() const { return equalTok_; }
inline const Expr *SetIndexExpr::value() const { return value_.get(); }

#endif
