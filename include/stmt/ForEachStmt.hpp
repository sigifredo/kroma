

#ifndef STMT_FOREACHSTMT_HPP
#define STMT_FOREACHSTMT_HPP

// kroma
#include <errors/RuntimeError.hpp>
#include <expressions/Expr.hpp>
#include <stmt/Stmt.hpp>
#include <Token.hpp>

/**
 * @class ForEachStmt
 * @brief `for iterator in iterable body`. The interpreter does not execute it yet.
 */
class ForEachStmt : public Stmt
{
public:
    ForEachStmt(const Token &iterator,
                std::unique_ptr<Expr> iterable,
                std::unique_ptr<Stmt> body)
        : body_(std::move(body)),
          iterable_(std::move(iterable)),
          iterator_(iterator) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &) const override;

    const Stmt *body() const;
    const Expr *iterable() const;
    const Token &iterator() const;

private:
    std::unique_ptr<Stmt> body_;
    std::unique_ptr<Expr> iterable_;
    Token iterator_;
};

inline std::string ForEachStmt::accept(const StmtVisitor &visitor) const { return visitor.visitForEachStmt(*this); }
inline void ForEachStmt::accept(InterpreterVisitor &) const { throw RuntimeError("'for' is not supported yet.", iterator_.line(), iterator_.column()); }
inline const Stmt *ForEachStmt::body() const { return body_.get(); }
inline const Expr *ForEachStmt::iterable() const { return iterable_.get(); }
inline const Token &ForEachStmt::iterator() const { return iterator_; }

#endif
