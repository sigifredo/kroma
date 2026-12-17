

// own
#include <Parser.hpp>

// kroma
#include <errors/FStringError.hpp>
#include <expressions/AssignExpr.hpp>
#include <expressions/BinaryExpr.hpp>
#include <expressions/CallExpr.hpp>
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
#include <FStringScanner.hpp>
#include <stmt/BlockStmt.hpp>
#include <stmt/ExpressionStmt.hpp>
#include <stmt/IfStmt.hpp>
#include <stmt/PrintStmt.hpp>
#include <stmt/VarStmt.hpp>

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens))
{
    if (tokens_.empty() || tokens_.back().type() != TokenType::_EOF)
    {
        const int line = tokens_.empty() ? 1 : tokens_.back().line();
        const int column = tokens_.empty() ? 1 : tokens_.back().column();
        tokens_.emplace_back(TokenType::_EOF, "", Value(), line, column);
    }
}

std::vector<std::unique_ptr<Stmt>> Parser::parse()
{
    std::vector<std::unique_ptr<Stmt>> statements;

    while (!isAtEnd())
    {
        if (auto stmt = declaration())
            statements.push_back(std::move(stmt));
    }

    return statements;
}

std::unique_ptr<Expr> Parser::assignment()
{
    auto expr = logicOr();

    if (match({TokenType::EQUAL}))
    {
        const Token equals = previous();
        auto value = assignment();

        if (auto *varExpr = dynamic_cast<VariableExpr *>(expr.get()))
            return std::make_unique<AssignExpr>(varExpr->name(), std::move(value));

        if (auto *indexExpr = dynamic_cast<IndexExpr *>(expr.get()))
            return std::make_unique<SetIndexExpr>(indexExpr->takeTarget(), indexExpr->takeIndex(), std::move(value), equals);

        throw errorAt(equals, "Invalid assignment target");
    }

    return expr;
}

std::unique_ptr<Expr> Parser::call()
{
    auto expr = primary();

    while (true)
    {
        if (match({TokenType::LEFT_PAREN}))
        {
            expr = finishCall(std::move(expr));
        }
        else if (match({TokenType::DOT}))
        {
            const Token name = consume(TokenType::IDENTIFIER, "Expected a property name after '.'");
            expr = std::make_unique<GetExpr>(std::move(expr), name);
        }
        else if (match({TokenType::LEFT_BRACKET}))
        {
            const Token leftBracket = previous();
            auto indexExpr = expression();

            consume(TokenType::RIGHT_BRACKET, "Expected ']' after the index");
            expr = std::make_unique<IndexExpr>(std::move(expr), std::move(indexExpr), leftBracket);
        }
        else
        {
            break;
        }
    }

    return expr;
}

std::unique_ptr<Expr> Parser::comparison()
{
    auto expr = range();

    while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL}))
    {
        const Token op = previous();
        auto right = range();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::equality()
{
    auto expr = comparison();

    while (match({TokenType::BANG_EQUAL, TokenType::EQUAL_EQUAL}))
    {
        const Token op = previous();
        auto right = comparison();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::expression()
{
    return assignment();
}

std::unique_ptr<Expr> Parser::factor()
{
    auto expr = unary();

    while (match({TokenType::SLASH, TokenType::STAR, TokenType::PERCENT}))
    {
        const Token op = previous();
        auto right = unary();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::finishCall(std::unique_ptr<Expr> callee)
{
    std::vector<std::unique_ptr<Expr>> arguments;

    if (!check(TokenType::RIGHT_PAREN))
    {
        do
        {
            arguments.push_back(expression());
        } while (match({TokenType::COMMA}));
    }

    const Token paren = consume(TokenType::RIGHT_PAREN, "Expected ')' after the arguments");
    return std::make_unique<CallExpr>(std::move(callee), paren, std::move(arguments));
}

std::unique_ptr<Expr> Parser::fstring()
{
    const Token fstringToken = previous();

    // The content starts after the `f` and the opening quote.
    FStringScanner scanner(fstringToken.literal().asString(), fstringToken.line(), fstringToken.column() + 2);
    const auto fragments = scanner.scanTokens();

    std::vector<std::unique_ptr<Expr>> parts;

    for (const auto &fragment : fragments)
    {
        if (fragment.size() == 1 && fragment[0].type() == TokenType::STRING)
        {
            parts.push_back(std::make_unique<LiteralExpr>(fragment[0].literal()));
        }
        else
        {
            std::vector<Token> exprTokens = fragment;
            const Token &last = fragment.back();
            exprTokens.emplace_back(TokenType::_EOF, "", Value(), last.line(), last.column());

            Parser subparser(std::move(exprTokens));
            parts.push_back(subparser.expression());

            if (!subparser.isAtEnd())
                throw errorAt(subparser.peek(), "Unexpected token in f-string expression");
        }
    }

    return std::make_unique<FStringExpr>(std::move(parts));
}

std::unique_ptr<Expr> Parser::logicAnd()
{
    auto expr = equality();

    while (match({TokenType::AND}))
    {
        const Token op = previous();
        auto right = equality();
        expr = std::make_unique<LogicalExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::logicOr()
{
    auto expr = logicAnd();

    while (match({TokenType::OR}))
    {
        const Token op = previous();
        auto right = logicAnd();
        expr = std::make_unique<LogicalExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::primary()
{
    if (match({TokenType::FALSE}))
        return std::make_unique<LiteralExpr>(Value(false));
    if (match({TokenType::TRUE}))
        return std::make_unique<LiteralExpr>(Value(true));
    if (match({TokenType::_NULL}))
        return std::make_unique<LiteralExpr>(Value());
    if (match({TokenType::NUMBER, TokenType::STRING}))
        return std::make_unique<LiteralExpr>(previous().literal());
    if (match({TokenType::FSTRING}))
        return fstring();
    if (match({TokenType::IDENTIFIER}))
        return std::make_unique<VariableExpr>(previous());

    if (match({TokenType::LEFT_PAREN}))
    {
        auto expr = expression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after the expression");
        return std::make_unique<GroupingExpr>(std::move(expr));
    }

    if (match({TokenType::LEFT_BRACKET}))
    {
        std::vector<std::unique_ptr<Expr>> elements;

        if (!check(TokenType::RIGHT_BRACKET))
        {
            do
            {
                elements.push_back(expression());
            } while (match({TokenType::COMMA}));
        }

        consume(TokenType::RIGHT_BRACKET, "Expected ']' after the list elements");
        return std::make_unique<ListExpr>(std::move(elements));
    }

    throw errorAt(peek(), "Expected an expression");
}

std::unique_ptr<Expr> Parser::range()
{
    auto start = term();

    if (match({TokenType::DOT_DOT}))
    {
        const Token dots = previous();
        auto end = term();
        std::unique_ptr<Expr> step = nullptr;

        if (match({TokenType::BY}))
            step = term();

        return std::make_unique<RangeExpr>(std::move(start), std::move(end), std::move(step), dots);
    }

    return start;
}

std::unique_ptr<Expr> Parser::term()
{
    auto expr = factor();

    while (match({TokenType::PLUS, TokenType::MINUS}))
    {
        const Token op = previous();
        auto right = factor();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }

    return expr;
}

std::unique_ptr<Expr> Parser::unary()
{
    if (match({TokenType::BANG, TokenType::MINUS}))
    {
        const Token op = previous();
        auto right = unary();
        return std::make_unique<UnaryExpr>(op, std::move(right));
    }

    return call();
}

std::unique_ptr<Stmt> Parser::block()
{
    std::vector<std::unique_ptr<Stmt>> statements;

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd())
    {
        if (auto decl = declaration())
            statements.push_back(std::move(decl));
    }

    consume(TokenType::RIGHT_BRACE, "Expected '}' to close the block");

    return std::make_unique<BlockStmt>(std::move(statements));
}

std::unique_ptr<Stmt> Parser::declaration()
{
    try
    {
        if (match({TokenType::LET, TokenType::CONST}))
            return varDeclaration(previous());

        if (check(TokenType::FUN))
            throw unsupported(peek(), "Functions are not supported");

        if (check(TokenType::CLASS))
            throw unsupported(peek(), "Classes are not supported");

        return statement();
    }
    catch (const ParseError &error)
    {
        errors_.push_back(error);

        // Constructs that are recognized but not implemented are skipped as a whole,
        // so their bodies do not produce a cascade of secondary errors.
        if (check(TokenType::FUN) || check(TokenType::CLASS) || check(TokenType::WHILE) || check(TokenType::FOR) ||
            check(TokenType::RETURN) || check(TokenType::BREAK) || check(TokenType::CONTINUE))
            skipUnsupported();
        else
            synchronize();

        return nullptr;
    }
}

std::unique_ptr<Stmt> Parser::expressionStatement()
{
    auto expr = expression();
    consume(TokenType::SEMICOLON, "Expected ';' after the expression");
    return std::make_unique<ExpressionStmt>(std::move(expr));
}

std::unique_ptr<Stmt> Parser::ifStatement()
{
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'if'");
    auto condition = expression();
    consume(TokenType::RIGHT_PAREN, "Expected ')' after the condition");

    auto thenBranch = statement();
    std::unique_ptr<Stmt> elseBranch = nullptr;

    if (match({TokenType::ELSE}))
        elseBranch = statement();

    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch), std::move(elseBranch));
}

std::unique_ptr<Stmt> Parser::printStatement()
{
    auto value = expression();
    consume(TokenType::SEMICOLON, "Expected ';' after the value to print");
    return std::make_unique<PrintStmt>(std::move(value));
}

std::unique_ptr<Stmt> Parser::statement()
{
    if (match({TokenType::LEFT_BRACE}))
        return block();
    if (match({TokenType::IF}))
        return ifStatement();
    if (match({TokenType::PRINT}))
        return printStatement();

    if (check(TokenType::WHILE))
        throw unsupported(peek(), "'while' loops are not supported");
    if (check(TokenType::FOR))
        throw unsupported(peek(), "'for' loops are not supported");
    if (check(TokenType::RETURN))
        throw unsupported(peek(), "'return' is not supported");
    if (check(TokenType::BREAK))
        throw unsupported(peek(), "'break' is not supported");
    if (check(TokenType::CONTINUE))
        throw unsupported(peek(), "'continue' is not supported");

    if (check(TokenType::LET) || check(TokenType::CONST))
        throw errorAt(peek(), "A variable declaration is not allowed here; wrap it in a block");

    return expressionStatement();
}

std::unique_ptr<Stmt> Parser::varDeclaration(const Token &modifier)
{
    const Token name = consume(TokenType::IDENTIFIER, "Expected a variable name");
    std::unique_ptr<Expr> initializer = nullptr;

    if (match({TokenType::EQUAL}))
        initializer = expression();

    consume(TokenType::SEMICOLON, "Expected ';' after the variable declaration");
    return std::make_unique<VarStmt>(name, std::move(initializer), modifier);
}

const Token &Parser::advance()
{
    if (!isAtEnd())
        current_++;

    return previous();
}

bool Parser::check(const TokenType &type) const
{
    if (isAtEnd())
        return false;

    return peek().type() == type;
}

const Token &Parser::consume(const TokenType &type, const std::string &message)
{
    if (check(type))
        return advance();

    throw errorAt(peek(), message);
}

ParseError Parser::errorAt(const Token &token, const std::string &message) const
{
    const std::string found = (token.type() == TokenType::_EOF) ? "end of input" : "'" + token.lexeme() + "'";
    return ParseError(message + " (found " + found + ")", token.line(), token.column());
}

bool Parser::isAtEnd() const
{
    return peek().type() == TokenType::_EOF;
}

bool Parser::match(const std::initializer_list<TokenType> &types)
{
    for (const auto &type : types)
    {
        if (check(type))
        {
            advance();
            return true;
        }
    }

    return false;
}

const Token &Parser::peek() const
{
    return tokens_[current_];
}

const Token &Parser::previous() const
{
    return tokens_[current_ - 1];
}

void Parser::skipUnsupported()
{
    int braces = 0;
    int parens = 0;

    while (!isAtEnd())
    {
        const Token &token = advance();

        switch (token.type())
        {
        case TokenType::LEFT_BRACE:
            braces++;
            break;
        case TokenType::RIGHT_BRACE:
            if (--braces <= 0)
                return;
            break;
        case TokenType::LEFT_PAREN:
            parens++;
            break;
        case TokenType::RIGHT_PAREN:
            parens--;
            break;
        case TokenType::SEMICOLON:
            if (braces == 0 && parens <= 0)
                return;
            break;
        default:
            break;
        }
    }
}

void Parser::synchronize()
{
    advance();

    while (!isAtEnd())
    {
        if (previous().type() == TokenType::SEMICOLON)
            return;

        switch (peek().type())
        {
        case TokenType::BREAK:
        case TokenType::CLASS:
        case TokenType::CONST:
        case TokenType::CONTINUE:
        case TokenType::FOR:
        case TokenType::FUN:
        case TokenType::IF:
        case TokenType::LET:
        case TokenType::PRINT:
        case TokenType::RETURN:
        case TokenType::WHILE:
            return;
        default:
            break;
        }

        advance();
    }
}

ParseError Parser::unsupported(const Token &token, const std::string &what) const
{
    return ParseError(what + " yet", token.line(), token.column());
}
