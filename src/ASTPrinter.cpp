

// own
#include <ASTPrinter.hpp>

// kroma
#include <expressions/AssignExpr.hpp>
#include <expressions/BinaryExpr.hpp>
#include <expressions/CallExpr.hpp>
#include <expressions/Expr.hpp>
#include <expressions/FStringExpr.hpp>
#include <expressions/GetExpr.hpp>
#include <expressions/GroupingExpr.hpp>
#include <expressions/IndexExpr.hpp>
#include <expressions/ListExpr.hpp>
#include <expressions/LiteralExpr.hpp>
#include <expressions/LogicalExpr.hpp>
#include <expressions/RangeExpr.hpp>
#include <expressions/SetIndexExpr.hpp>
#include <expressions/UnaryExpr.hpp>
#include <expressions/VariableExpr.hpp>
#include <stmt/BlockStmt.hpp>
#include <stmt/ClassStmt.hpp>
#include <stmt/ExpressionStmt.hpp>
#include <stmt/ForEachStmt.hpp>
#include <stmt/ForRangeStmt.hpp>
#include <stmt/FunctionStmt.hpp>
#include <stmt/IfStmt.hpp>
#include <stmt/PrintStmt.hpp>
#include <stmt/ReturnStmt.hpp>
#include <stmt/VarStmt.hpp>

std::string ASTPrinter::print(const Expr *expr) const
{
    return expr->accept(*this);
}

std::string ASTPrinter::print(const Stmt *stmt) const
{
    return stmt->accept(*this);
}

std::string ASTPrinter::visit(const AssignExpr &expr) const
{
    return "[assign " + expr.name().lexeme() + " = " + print(expr.value()) + "]";
}

std::string ASTPrinter::visit(const BinaryExpr &expr) const
{
    return "[binary " + print(expr.left()) + " " + expr.op().lexeme() + " " + print(expr.right()) + "]";
}

std::string ASTPrinter::visit(const CallExpr &expr) const
{
    std::string result = "[call " + print(expr.callee());

    for (const Expr *arg : expr.arguments())
        result += " " + print(arg);

    return result + "]";
}

std::string ASTPrinter::visit(const FStringExpr &expr) const
{
    std::string result = "[fstring";

    for (const auto &part : expr.parts())
        result += " " + print(part.get());

    return result + "]";
}

std::string ASTPrinter::visit(const GetExpr &expr) const
{
    return "[get " + print(expr.object()) + " ." + expr.name().lexeme() + "]";
}

std::string ASTPrinter::visit(const GroupingExpr &expr) const
{
    return "[group " + print(expr.expression()) + "]";
}

std::string ASTPrinter::visit(const IndexExpr &expr) const
{
    return "[index " + print(expr.target()) + " " + print(expr.index()) + "]";
}

std::string ASTPrinter::visit(const ListExpr &expr) const
{
    std::string result = "[list";

    for (const auto &element : expr.elements())
        result += " " + print(element.get());

    return result + "]";
}

std::string ASTPrinter::visit(const LiteralExpr &expr) const
{
    const Value &value = expr.value();
    return value.isString() ? "[literal \"" + value.toString() + "\"]" : "[literal " + value.toString() + "]";
}

std::string ASTPrinter::visit(const LogicalExpr &expr) const
{
    return "[logical " + print(expr.left()) + " " + expr.op().lexeme() + " " + print(expr.right()) + "]";
}

std::string ASTPrinter::visit(const RangeExpr &expr) const
{
    std::string result = "[range " + print(expr.start()) + " .. " + print(expr.end());

    if (expr.step())
        result += " by " + print(expr.step());

    return result + "]";
}

std::string ASTPrinter::visit(const SetIndexExpr &expr) const
{
    return "[set-index " + print(expr.target()) + " " + print(expr.index()) + " = " + print(expr.value()) + "]";
}

std::string ASTPrinter::visit(const UnaryExpr &expr) const
{
    return "[unary " + expr.op().lexeme() + " " + print(expr.right()) + "]";
}

std::string ASTPrinter::visit(const VariableExpr &expr) const
{
    return expr.name().lexeme();
}

std::string ASTPrinter::visitBlockStmt(const BlockStmt &stmt) const
{
    std::string result = "(block";

    for (const auto &child : stmt.statements())
        result += " " + print(child.get());

    return result + ")";
}

std::string ASTPrinter::visitClassStmt(const ClassStmt &stmt) const
{
    std::string result = "(class " + stmt.name().lexeme();

    if (stmt.superclass())
        result += " < " + print(stmt.superclass());

    for (const auto &field : stmt.fields())
        result += " " + print(field.get());

    for (const auto &method : stmt.methods())
        result += " " + print(method.get());

    return result + ")";
}

std::string ASTPrinter::visitExpressionStmt(const ExpressionStmt &stmt) const
{
    return "(expr " + print(stmt.expression()) + ")";
}

std::string ASTPrinter::visitForEachStmt(const ForEachStmt &stmt) const
{
    return "(for " + stmt.iterator().lexeme() + " in " + print(stmt.iterable()) + " " + print(stmt.body()) + ")";
}

std::string ASTPrinter::visitForRangeStmt(const ForRangeStmt &stmt) const
{
    std::string result = "(for " + stmt.iterator().lexeme() + " in " + print(stmt.start()) + " .. " + print(stmt.end());

    if (stmt.step())
        result += " by " + print(stmt.step());

    return result + " " + print(stmt.body()) + ")";
}

std::string ASTPrinter::visitFunctionStmt(const FunctionStmt &stmt) const
{
    std::string result = "(fun " + stmt.name().lexeme() + " (";
    bool first = true;

    for (const auto &param : stmt.params())
    {
        result += (first ? "" : " ") + param->name().lexeme();
        first = false;
    }

    result += ")";

    for (const auto &child : stmt.body())
        result += " " + print(child.get());

    return result + ")";
}

std::string ASTPrinter::visitIfStmt(const IfStmt &stmt) const
{
    std::string result = "(if " + print(stmt.condition()) + " " + print(stmt.thenBranch());

    if (stmt.elseBranch())
        result += " " + print(stmt.elseBranch());

    return result + ")";
}

std::string ASTPrinter::visitPrintStmt(const PrintStmt &stmt) const
{
    return "(print " + print(stmt.expression()) + ")";
}

std::string ASTPrinter::visitReturnStmt(const ReturnStmt &stmt) const
{
    return stmt.value() ? "(return " + print(stmt.value()) + ")" : "(return)";
}

std::string ASTPrinter::visitVarStmt(const VarStmt &stmt) const
{
    std::string result = "(" + stmt.modifier().lexeme() + " " + stmt.name().lexeme();

    if (stmt.initializer())
        result += " = " + print(stmt.initializer());

    return result + ")";
}
