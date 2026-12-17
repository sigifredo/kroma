

#ifndef STMT_RETURNSTMT_HPP
#define STMT_RETURNSTMT_HPP

// kroma
#include <errors/RuntimeError.hpp>
#include <expressions/Expr.hpp>
#include <stmt/Stmt.hpp>
#include <Token.hpp>

/**
 * @class ReturnStmt
 * @brief `return [value];`. The interpreter does not execute it yet (functions are not supported).
 */
class ReturnStmt : public Stmt
{
public:
    ReturnStmt(const Token &keyword, std::unique_ptr<Expr> value = nullptr)
        : keyword_(keyword), value_(std::move(value)) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &) const override;

    const Token &keyword() const;
    const Expr *value() const;

private:
    Token keyword_;
    std::unique_ptr<Expr> value_;
};

inline std::string ReturnStmt::accept(const StmtVisitor &visitor) const { return visitor.visitReturnStmt(*this); }
inline void ReturnStmt::accept(InterpreterVisitor &) const { throw RuntimeError("'return' is not supported yet.", keyword_.line(), keyword_.column()); }
inline const Token &ReturnStmt::keyword() const { return keyword_; }
inline const Expr *ReturnStmt::value() const { return value_.get(); }

#endif
