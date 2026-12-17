

#ifndef TOKENTYPE_HPP
#define TOKENTYPE_HPP

// std
#include <optional>
#include <string>

enum class TokenType
{
    // Single character token
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACE,
    RIGHT_BRACE,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    COMMA,
    DOT,
    SEMICOLON,

    // Logical
    AND,
    OR,
    TRUE,
    FALSE,
    BANG,
    BANG_EQUAL,
    EQUAL_EQUAL,
    GREATER,
    GREATER_EQUAL,
    LESS,
    LESS_EQUAL,

    // Math
    EQUAL,
    MINUS,
    PERCENT,
    PLUS,
    SLASH,
    STAR,

    // Literals
    IDENTIFIER,
    FSTRING,
    STRING,
    NUMBER,

    // Keywords
    BREAK,
    CLASS,
    CONST,
    CONTINUE,
    ELSE,
    _EOF,
    FOR,
    FUN,
    IF,
    LET,
    _NULL,
    PRINT,
    RETURN,
    SUPER,
    THIS,
    WHILE,

    // Ranges
    DOT_DOT,
    BY,

    UNKNOWN
};

std::optional<TokenType> matchToken(const std::string &lexeme);

/**
 * @brief Returns the readable name of a token type (for example `LEFT_PAREN`).
 */
const char *tokenTypeName(const TokenType &type);

#endif