

#ifndef STMT_PRINTSTMT_HPP
#define STMT_PRINTSTMT_HPP

// kroma
#include <expressions/Expr.hpp>
#include <stmt/Stmt.hpp>
#include <Token.hpp>

class PrintStmt : public Stmt
{
public:
    explicit PrintStmt(std::unique_ptr<Expr> expression)
        : expression_(std::move(expression)) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &interpreter) const override;
    const Expr *expression() const;

private:
    std::unique_ptr<Expr> expression_;
};

inline std::string PrintStmt::accept(const StmtVisitor &visitor) const { return visitor.visitPrintStmt(*this); }
inline void PrintStmt::accept(InterpreterVisitor &interpreter) const { interpreter.visitPrintStmt(*this); }
inline const Expr *PrintStmt::expression() const { return expression_.get(); }

#endif