

#ifndef ASTPRINTER_HPP
#define ASTPRINTER_HPP

// kroma
#include <expressions/ExprVisitor.hpp>
#include <stmt/StmtVisitor.hpp>

// std
#include <string>

class Expr;
class Stmt;

/**
 * @class ASTPrinter
 * @brief Renders an abstract syntax tree as text (used by the `-d` option and by the tests).
 *
 * Expressions print as `[kind ...]` and statements as `(kind ...)`.
 */
class ASTPrinter : public ExprVisitor, public StmtVisitor
{
public:
    ASTPrinter() = default;

    std::string print(const Expr *expr) const;
    std::string print(const Stmt *stmt) const;

    // --- ExprVisitor ---
    std::string visit(const AssignExpr &expr) const override;

    std::string visit(const BinaryExpr &expr) const override;
    std::string visit(const CallExpr &expr) const override;
    std::string visit(const FStringExpr &expr) const override;
    std::string visit(const GetExpr &expr) const override;
    std::string visit(const GroupingExpr &expr) const override;
    std::string visit(const IndexExpr &expr) const override;
    std::string visit(const ListExpr &expr) const override;
    std::string visit(const LiteralExpr &expr) const override;
    std::string visit(const LogicalExpr &expr) const override;
    std::string visit(const RangeExpr &expr) const override;
    std::string visit(const SetIndexExpr &expr) const override;
    std::string visit(const UnaryExpr &expr) const override;
    std::string visit(const VariableExpr &expr) const override;

    // --- StmtVisitor ---
    std::string visitBlockStmt(const BlockStmt &stmt) const override;

    std::string visitClassStmt(const ClassStmt &stmt) const override;
    std::string visitExpressionStmt(const ExpressionStmt &stmt) const override;
    std::string visitForEachStmt(const ForEachStmt &stmt) const override;
    std::string visitForRangeStmt(const ForRangeStmt &stmt) const override;
    std::string visitFunctionStmt(const FunctionStmt &stmt) const override;
    std::string visitIfStmt(const IfStmt &stmt) const override;
    std::string visitPrintStmt(const PrintStmt &stmt) const override;
    std::string visitReturnStmt(const ReturnStmt &stmt) const override;
    std::string visitVarStmt(const VarStmt &stmt) const override;
};

#endif
