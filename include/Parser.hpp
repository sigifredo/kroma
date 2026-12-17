

#ifndef PARSER_HPP
#define PARSER_HPP

// kroma
#include <errors/ParseError.hpp>
#include <expressions/Expr.hpp>
#include <stmt/Stmt.hpp>
#include <Token.hpp>

// std
#include <memory>
#include <vector>

/**
 * @class Parser
 * @brief Recursive-descent parser that turns tokens into statements.
 *
 * Syntax errors do not abort parsing: each one is recorded (see `errors()`), the parser
 * resynchronizes at the next statement and keeps going, so several errors can be reported at once.
 */
class Parser
{
public:
    /// @param tokens Token list; an `_EOF` token is appended if it is missing.
    explicit Parser(std::vector<Token> tokens);

    /// Syntax errors found by `parse()`.
    const std::vector<ParseError> &errors() const;

    /// True if `parse()` found at least one syntax error.
    bool hadError() const;

    /// Parses the whole token list. Statements with errors are dropped.
    std::vector<std::unique_ptr<Stmt>> parse();

private:
    size_t current_ = 0;
    std::vector<ParseError> errors_;
    std::vector<Token> tokens_;

    const Token &advance();

    // Expressions
    std::unique_ptr<Expr> assignment();

    // Statements
    std::unique_ptr<Stmt> block();

    std::unique_ptr<Expr> call();
    bool check(const TokenType &type) const;
    std::unique_ptr<Expr> comparison();
    const Token &consume(const TokenType &type, const std::string &message);
    std::unique_ptr<Stmt> declaration();
    std::unique_ptr<Expr> equality();
    ParseError errorAt(const Token &token, const std::string &message) const;
    std::unique_ptr<Expr> expression();
    std::unique_ptr<Stmt> expressionStatement();
    std::unique_ptr<Expr> factor();
    std::unique_ptr<Expr> finishCall(std::unique_ptr<Expr> callee);
    std::unique_ptr<Expr> fstring();
    std::unique_ptr<Stmt> ifStatement();
    bool isAtEnd() const;
    std::unique_ptr<Expr> logicAnd();
    std::unique_ptr<Expr> logicOr();
    bool match(const std::initializer_list<TokenType> &types);
    const Token &peek() const;
    const Token &previous() const;
    std::unique_ptr<Expr> primary();
    std::unique_ptr<Stmt> printStatement();
    std::unique_ptr<Expr> range();
    void skipUnsupported();
    std::unique_ptr<Stmt> statement();
    void synchronize();
    std::unique_ptr<Expr> term();
    std::unique_ptr<Expr> unary();
    ParseError unsupported(const Token &token, const std::string &what) const;
    std::unique_ptr<Stmt> varDeclaration(const Token &modifier);
};

inline const std::vector<ParseError> &Parser::errors() const { return errors_; }
inline bool Parser::hadError() const { return !errors_.empty(); }

#endif
