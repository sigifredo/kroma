

// own
#include <Interpreter.hpp>

// kroma
#include <errors/IndexError.hpp>
#include <errors/RuntimeError.hpp>
#include <errors/ValueError.hpp>
#include <expressions/AssignExpr.hpp>
#include <expressions/BinaryExpr.hpp>
#include <expressions/CallExpr.hpp>
#include <expressions/Expr.hpp>
#include <expressions/FStringExpr.hpp>
#include <expressions/GetExpr.hpp>
#include <expressions/GroupingExpr.hpp>
#include <expressions/IndexExpr.hpp>
#include <expressions/ListExpr.hpp>
#include <expressions/LogicalExpr.hpp>
#include <expressions/RangeExpr.hpp>
#include <expressions/SetIndexExpr.hpp>
#include <expressions/UnaryExpr.hpp>
#include <expressions/VariableExpr.hpp>
#include <stmt/BlockStmt.hpp>
#include <stmt/ExpressionStmt.hpp>
#include <stmt/IfStmt.hpp>
#include <stmt/PrintStmt.hpp>
#include <stmt/VarStmt.hpp>

// std
#include <algorithm>
#include <cmath>

namespace
{
    /// Largest number of elements a range may materialize.
    constexpr std::size_t MaxRangeElements = 5'000'000;

    bool isAlmostInt(const double &x)
    {
        const double r = std::round(x);
        return std::abs(x - r) <= 1e-9 * std::max(1.0, std::abs(x));
    }

    [[noreturn]] void fail(const Token &token, const std::string &message)
    {
        throw RuntimeError(message, token.line(), token.column());
    }

    /// Adds the location of `token` to an error raised without one (for example by `Environment`).
    [[noreturn]] void rethrowAt(const RuntimeError &error, const Token &token)
    {
        if (error.line() > 0)
            throw error;

        throw RuntimeError(error.message(), token.line(), token.column());
    }

    double finiteNumber(const Value &v, const std::string &what, const Token &token)
    {
        if (!v.isNumber())
            fail(token, what + " must be a number, got " + v.typeName() + " '" + v.toString() + "'.");

        const double d = v.asNumber();

        if (!std::isfinite(d))
            fail(token, what + " cannot be NaN or infinite, got '" + v.toString() + "'.");

        return d;
    }

    /// Converts a Kroma index (negative values count from the end) into a valid position of a list of `size` elements.
    std::size_t resolveIndex(const Value &indexValue, const std::size_t &size, const Token &token)
    {
        const double d = finiteNumber(indexValue, "List index", token);

        if (!isAlmostInt(d))
            fail(token, "List index must be an integer, got '" + indexValue.toString() + "'.");

        long long idx = std::llround(d);
        const long long n = static_cast<long long>(size);
        const long long original = idx;

        if (idx < 0)
            idx += n;

        if (idx < 0 || idx >= n)
            throw IndexError("Index " + std::to_string(original) + " is out of range for a list of length " + std::to_string(size) + ".", token.line(), token.column());

        return static_cast<std::size_t>(idx);
    }

    Value numericOperation(const Token &op, const Value &left, const Value &right)
    {
        if (!left.isNumber() || !right.isNumber())
            fail(op, "Operands of '" + op.lexeme() + "' must be numbers, got " + left.typeName() + " and " + right.typeName() + ".");

        const double a = left.asNumber();
        const double b = right.asNumber();

        switch (op.type())
        {
        case TokenType::MINUS:
            return Value(a - b);
        case TokenType::STAR:
            return Value(a * b);
        case TokenType::SLASH:
            if (b == 0)
                fail(op, "Division by zero.");
            return Value(a / b);
        case TokenType::PERCENT:
        {
            if (b == 0)
                fail(op, "Modulo by zero.");

            // The result takes the sign of the divisor (like Python), which is handy for wrapping coordinates.
            double r = std::fmod(a, b);

            if (r != 0 && ((r < 0) != (b < 0)))
                r += b;

            return Value(r);
        }
        default:
            fail(op, "Unknown binary operator '" + op.lexeme() + "'.");
        }
    }

    Value orderingOperation(const Token &op, const Value &left, const Value &right)
    {
        int cmp = 0;
        bool unordered = false;

        if (left.isNumber() && right.isNumber())
        {
            const double a = left.asNumber();
            const double b = right.asNumber();
            unordered = std::isnan(a) || std::isnan(b);
            cmp = (a < b) ? -1 : (a > b ? 1 : 0);
        }
        else if (left.isString() && right.isString())
        {
            cmp = left.asString().compare(right.asString());
        }
        else
        {
            fail(op, "Operands of '" + op.lexeme() + "' must be two numbers or two strings, got " + left.typeName() + " and " + right.typeName() + ".");
        }

        if (unordered)
            return Value(false);

        switch (op.type())
        {
        case TokenType::GREATER:
            return Value(cmp > 0);
        case TokenType::GREATER_EQUAL:
            return Value(cmp >= 0);
        case TokenType::LESS:
            return Value(cmp < 0);
        default:
            return Value(cmp <= 0);
        }
    }
}

Interpreter::Interpreter(std::ostream &out, const bool &allowRedeclaration)
    : allowRedeclaration_(allowRedeclaration),
      environment_(std::make_shared<Environment>()),
      globals_(environment_),
      out_(&out) {}

void Interpreter::interpret(const std::vector<std::unique_ptr<Stmt>> &statements)
{
    for (const auto &stmt : statements)
        execute(*stmt);
}

void Interpreter::printVariables() const
{
    environment_->debugPrint();
}

Value Interpreter::visitAssignExpr(const AssignExpr &expr)
{
    Value value = evaluate(*expr.value());

    try
    {
        environment_->assign(expr.name().lexeme(), value);
    }
    catch (const RuntimeError &e)
    {
        rethrowAt(e, expr.name());
    }

    return value;
}

Value Interpreter::visitBinaryExpr(const BinaryExpr &expr)
{
    const Value left = evaluate(*expr.left());
    const Value right = evaluate(*expr.right());
    const Token &op = expr.op();

    switch (op.type())
    {
    case TokenType::PLUS:
        if (left.isNumber() && right.isNumber())
            return Value(left.asNumber() + right.asNumber());

        if (left.isString() && right.isString())
            return Value(left.asString() + right.asString());

        fail(op, std::string("Operands of '+' must be two numbers or two strings, got ") + left.typeName() + " and " + right.typeName() + ".");

    case TokenType::MINUS:
    case TokenType::STAR:
    case TokenType::SLASH:
    case TokenType::PERCENT:
        return numericOperation(op, left, right);

    case TokenType::EQUAL_EQUAL:
        return Value(left == right);

    case TokenType::BANG_EQUAL:
        return Value(left != right);

    case TokenType::GREATER:
    case TokenType::GREATER_EQUAL:
    case TokenType::LESS:
    case TokenType::LESS_EQUAL:
        return orderingOperation(op, left, right);

    default:
        fail(op, "Unknown binary operator '" + op.lexeme() + "'.");
    }
}

void Interpreter::visitBlockStmt(const BlockStmt &stmt)
{
    executeBlock(stmt.statements(), std::make_shared<Environment>(environment_));
}

Value Interpreter::visitCallExpr(const CallExpr &expr)
{
    fail(expr.paren(), "Function calls are not supported yet.");
}

void Interpreter::visitExpressionStmt(const ExpressionStmt &stmt)
{
    evaluate(*stmt.expression());
}

Value Interpreter::visitFStringExpr(const FStringExpr &expr)
{
    std::string result;

    for (const auto &part : expr.parts())
        result += evaluate(*part).toString();

    return Value(result);
}

Value Interpreter::visitGetExpr(const GetExpr &expr)
{
    fail(expr.name(), "Property access is not supported yet.");
}

Value Interpreter::visitGroupingExpr(const GroupingExpr &expr)
{
    return evaluate(*expr.expression());
}

void Interpreter::visitIfStmt(const IfStmt &stmt)
{
    if (evaluate(*stmt.condition()).isTruthy())
        execute(*stmt.thenBranch());
    else if (stmt.elseBranch())
        execute(*stmt.elseBranch());
}

Value Interpreter::visitIndexExpr(const IndexExpr &expr)
{
    const Value target = evaluate(*expr.target());
    const Value index = evaluate(*expr.index());
    const Token &token = expr.token();

    if (!target.isList())
        fail(token, std::string("Only lists can be indexed, got ") + target.typeName() + ".");

    const auto &list = target.asList();

    return list[resolveIndex(index, list.size(), token)];
}

Value Interpreter::visitListExpr(const ListExpr &expr)
{
    std::vector<Value> list;
    list.reserve(expr.elements().size());

    for (const auto &element : expr.elements())
        list.push_back(evaluate(*element));

    return Value(std::move(list));
}

Value Interpreter::visitLogicalExpr(const LogicalExpr &expr)
{
    Value left = evaluate(*expr.left());

    if (expr.op().type() == TokenType::OR)
    {
        if (left.isTruthy())
            return left;
    }
    else if (expr.op().type() == TokenType::AND)
    {
        if (!left.isTruthy())
            return left;
    }
    else
    {
        fail(expr.op(), "Unknown logical operator '" + expr.op().lexeme() + "'.");
    }

    return evaluate(*expr.right());
}

void Interpreter::visitPrintStmt(const PrintStmt &stmt)
{
    *out_ << evaluate(*stmt.expression()) << std::endl;
}

Value Interpreter::visitRangeExpr(const RangeExpr &expr)
{
    const Token &token = expr.token();
    const Value startValue = evaluate(*expr.start());
    const Value endValue = evaluate(*expr.end());
    const Value stepValue = expr.step() ? evaluate(*expr.step()) : Value(1);

    const double start = finiteNumber(startValue, "Range start", token);
    const double end = finiteNumber(endValue, "Range end", token);
    const double step = finiteNumber(stepValue, "Range step", token);

    if (step == 0.0)
        throw ValueError("Range step cannot be zero.", token.line(), token.column());

    const bool wantInts = isAlmostInt(start) && isAlmostInt(end) && isAlmostInt(step);
    auto element = [&](const double &x)
    {
        return wantInts ? Value(static_cast<int64_t>(std::llround(x))) : Value(x);
    };

    if (start == end)
        return Value(std::vector<Value>{element(start)});

    const int dir = (end > start) ? 1 : -1;
    const int sgn = (step > 0.0) ? 1 : -1;

    if (sgn != dir)
    {
        throw ValueError("Range step must point towards the end: use a positive step for ascending ranges and a negative one for descending ranges (start=" +
                             Value(start).toString() + ", end=" + Value(end).toString() + ", step=" + Value(step).toString() + ").",
                         token.line(), token.column());
    }

    const double absStep = std::abs(step);

    if (start + step == start)
        throw ValueError("Range step is too small to make progress.", token.line(), token.column());

    const double eps = std::max(1e-12, absStep * 1e-12);
    const double count = std::floor((std::abs(end - start) + eps) / absStep) + 1.0;

    if (count > static_cast<double>(MaxRangeElements))
    {
        throw ValueError("Range too large: " + Value(count).toString() + " elements (the limit is " + std::to_string(MaxRangeElements) + ").",
                         token.line(), token.column());
    }

    const std::size_t n = static_cast<std::size_t>(count);
    std::vector<Value> out;
    out.reserve(n);

    // Each element is computed from the start (not accumulated) so rounding errors do not build up.
    for (std::size_t i = 0; i < n; ++i)
        out.push_back(element(start + static_cast<double>(i) * step));

    return Value(std::move(out));
}

Value Interpreter::visitSetIndexExpr(const SetIndexExpr &expr)
{
    const Value target = evaluate(*expr.target());
    const Value index = evaluate(*expr.index());
    Value value = evaluate(*expr.value());
    const Token &token = expr.token();

    if (!target.isList())
        fail(token, std::string("Only lists support index assignment, got ") + target.typeName() + ".");

    auto &list = target.mutableList();
    list[resolveIndex(index, list.size(), token)] = value;

    return value;
}

Value Interpreter::visitUnaryExpr(const UnaryExpr &expr)
{
    const Value right = evaluate(*expr.right());

    switch (expr.op().type())
    {
    case TokenType::MINUS:
        if (!right.isNumber())
            fail(expr.op(), std::string("Operand of '-' must be a number, got ") + right.typeName() + ".");

        return Value(-right.asNumber());

    case TokenType::BANG:
        return Value(!right.isTruthy());

    default:
        fail(expr.op(), "Unknown unary operator '" + expr.op().lexeme() + "'.");
    }
}

Value Interpreter::visitVariableExpr(const VariableExpr &expr)
{
    try
    {
        return environment_->get(expr.name().lexeme());
    }
    catch (const RuntimeError &e)
    {
        rethrowAt(e, expr.name());
    }
}

void Interpreter::visitVarStmt(const VarStmt &stmt)
{
    Value value;

    if (stmt.initializer())
        value = evaluate(*stmt.initializer());

    const bool replace = allowRedeclaration_ && environment_ == globals_;

    try
    {
        environment_->define(stmt.name().lexeme(), value, stmt.modifier().type() == TokenType::CONST, replace);
    }
    catch (const RuntimeError &e)
    {
        rethrowAt(e, stmt.name());
    }
}

Value Interpreter::evaluate(const Expr &expr)
{
    return expr.accept(*this);
}

void Interpreter::execute(const Stmt &stmt)
{
    stmt.accept(*this);
}

void Interpreter::executeBlock(const std::vector<std::unique_ptr<Stmt>> &statements, std::shared_ptr<Environment> newEnv)
{
    std::shared_ptr<Environment> previous = environment_;
    environment_ = newEnv;

    try
    {
        for (const auto &stmt : statements)
            execute(*stmt);
    }
    catch (...)
    {
        environment_ = previous;
        throw;
    }

    environment_ = previous;
}
