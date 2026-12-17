

#ifndef INTERPRETER_HPP
#define INTERPRETER_HPP

// kroma
#include <Environment.hpp>
#include <InterpreterVisitor.hpp>

// std
#include <iostream>
#include <memory>
#include <vector>

class Expr;
class Stmt;
class VarStmt;

/**
 * @class Interpreter
 * @brief Tree-walking evaluator for Kroma programs.
 *
 * Errors are reported by throwing `RuntimeError` (or a subclass) with the location of
 * the offending token; the interpreter never catches them.
 */
class Interpreter : public InterpreterVisitor
{
public:
    /**
     * @param out Stream used by `print`.
     * @param allowRedeclaration If true, `let`/`const` may redeclare a variable of the global scope (REPL behavior).
     */
    explicit Interpreter(std::ostream &out = std::cout, const bool &allowRedeclaration = false);

    void interpret(const std::vector<std::unique_ptr<Stmt>> &statements);
    void printVariables() const;
    Value visitAssignExpr(const AssignExpr &expr) override;
    Value visitBinaryExpr(const BinaryExpr &expr) override;
    void visitBlockStmt(const BlockStmt &stmt) override;
    Value visitCallExpr(const CallExpr &expr) override;
    void visitExpressionStmt(const ExpressionStmt &stmt) override;
    Value visitFStringExpr(const FStringExpr &expr) override;
    Value visitGetExpr(const GetExpr &expr) override;
    Value visitGroupingExpr(const GroupingExpr &expr) override;
    void visitIfStmt(const IfStmt &stmt) override;
    Value visitIndexExpr(const IndexExpr &expr) override;
    Value visitListExpr(const ListExpr &expr) override;
    Value visitLogicalExpr(const LogicalExpr &expr) override;
    void visitPrintStmt(const PrintStmt &stmt) override;
    Value visitRangeExpr(const RangeExpr &expr) override;
    Value visitSetIndexExpr(const SetIndexExpr &expr) override;
    Value visitUnaryExpr(const UnaryExpr &expr) override;
    Value visitVariableExpr(const VariableExpr &expr) override;
    void visitVarStmt(const VarStmt &stmt) override;

private:
    bool allowRedeclaration_;
    std::shared_ptr<Environment> environment_;
    std::shared_ptr<Environment> globals_;
    std::ostream *out_;

    Value evaluate(const Expr &expr);
    void execute(const Stmt &stmt);
    void executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements, std::shared_ptr<Environment> newEnv);
};

#endif
