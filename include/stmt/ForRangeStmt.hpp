

#ifndef STMT_FORRANGESTMT_HPP
#define STMT_FORRANGESTMT_HPP

// kroma
#include <errors/RuntimeError.hpp>
#include <expressions/Expr.hpp>
#include <stmt/Stmt.hpp>
#include <Token.hpp>

/**
 * @class ForRangeStmt
 * @brief `for iterator in start..end [by step] body`. The interpreter does not execute it yet.
 */
class ForRangeStmt : public Stmt
{
public:
    ForRangeStmt(const Token &iterator,
                 std::unique_ptr<Expr> start,
                 std::unique_ptr<Expr> end,
                 std::unique_ptr<Stmt> body,
                 std::unique_ptr<Expr> step = nullptr)
        : body_(std::move(body)),
          end_(std::move(end)),
          iterator_(iterator),
          start_(std::move(start)),
          step_(std::move(step)) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &) const override;

    const Stmt *body() const;
    const Expr *end() const;
    const Token &iterator() const;
    const Expr *start() const;
    const Expr *step() const;

private:
    std::unique_ptr<Stmt> body_;
    std::unique_ptr<Expr> end_;
    Token iterator_;
    std::unique_ptr<Expr> start_;
    std::unique_ptr<Expr> step_;
};

inline std::string ForRangeStmt::accept(const StmtVisitor &visitor) const { return visitor.visitForRangeStmt(*this); }
inline void ForRangeStmt::accept(InterpreterVisitor &) const { throw RuntimeError("'for' is not supported yet.", iterator_.line(), iterator_.column()); }
inline const Stmt *ForRangeStmt::body() const { return body_.get(); }
inline const Expr *ForRangeStmt::end() const { return end_.get(); }
inline const Token &ForRangeStmt::iterator() const { return iterator_; }
inline const Expr *ForRangeStmt::start() const { return start_.get(); }
inline const Expr *ForRangeStmt::step() const { return step_.get(); }

#endif
