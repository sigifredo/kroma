

// own
#include <TokenType.hpp>

// std
#include <unordered_map>

namespace
{
    const std::unordered_map<std::string, TokenType> token_map = {
        {"(", TokenType::LEFT_PAREN},
        {")", TokenType::RIGHT_PAREN},
        {"{", TokenType::LEFT_BRACE},
        {"}", TokenType::RIGHT_BRACE},
        {"[", TokenType::LEFT_BRACKET},
        {"]", TokenType::RIGHT_BRACKET},
        {",", TokenType::COMMA},
        {".", TokenType::DOT},
        {"-", TokenType::MINUS},
        {"%", TokenType::PERCENT},
        {"+", TokenType::PLUS},
        {";", TokenType::SEMICOLON},
        {"/", TokenType::SLASH},
        {"*", TokenType::STAR},

        // One or two character token
        {"!", TokenType::BANG},
        {"!=", TokenType::BANG_EQUAL},
        {"=", TokenType::EQUAL},
        {"==", TokenType::EQUAL_EQUAL},
        {">", TokenType::GREATER},
        {">=", TokenType::GREATER_EQUAL},
        {"<", TokenType::LESS},
        {"<=", TokenType::LESS_EQUAL},
        {"and", TokenType::AND},
        {"break", TokenType::BREAK},
        {"class", TokenType::CLASS},
        {"const", TokenType::CONST},
        {"continue", TokenType::CONTINUE},
        {"else", TokenType::ELSE},
        {"false", TokenType::FALSE},
        {"for", TokenType::FOR},
        {"fun", TokenType::FUN},
        {"if", TokenType::IF},
        {"let", TokenType::LET},
        {"null", TokenType::_NULL},
        {"or", TokenType::OR},
        {"print", TokenType::PRINT},
        {"return", TokenType::RETURN},
        {"super", TokenType::SUPER},
        {"this", TokenType::THIS},
        {"true", TokenType::TRUE},
        {"while", TokenType::WHILE},
        {"..", TokenType::DOT_DOT},
        {"by", TokenType::BY}};
}

std::optional<TokenType> matchToken(const std::string &lexeme)
{
    auto it = token_map.find(lexeme);

    if (it != token_map.end())
    {
        return it->second;
    }

    return std::nullopt;
}

const char *tokenTypeName(const TokenType &type)
{
    switch (type)
    {
    case TokenType::LEFT_PAREN:
        return "LEFT_PAREN";
    case TokenType::RIGHT_PAREN:
        return "RIGHT_PAREN";
    case TokenType::LEFT_BRACE:
        return "LEFT_BRACE";
    case TokenType::RIGHT_BRACE:
        return "RIGHT_BRACE";
    case TokenType::LEFT_BRACKET:
        return "LEFT_BRACKET";
    case TokenType::RIGHT_BRACKET:
        return "RIGHT_BRACKET";
    case TokenType::COMMA:
        return "COMMA";
    case TokenType::DOT:
        return "DOT";
    case TokenType::SEMICOLON:
        return "SEMICOLON";
    case TokenType::AND:
        return "AND";
    case TokenType::OR:
        return "OR";
    case TokenType::TRUE:
        return "TRUE";
    case TokenType::FALSE:
        return "FALSE";
    case TokenType::BANG:
        return "BANG";
    case TokenType::BANG_EQUAL:
        return "BANG_EQUAL";
    case TokenType::EQUAL_EQUAL:
        return "EQUAL_EQUAL";
    case TokenType::GREATER:
        return "GREATER";
    case TokenType::GREATER_EQUAL:
        return "GREATER_EQUAL";
    case TokenType::LESS:
        return "LESS";
    case TokenType::LESS_EQUAL:
        return "LESS_EQUAL";
    case TokenType::EQUAL:
        return "EQUAL";
    case TokenType::MINUS:
        return "MINUS";
    case TokenType::PERCENT:
        return "PERCENT";
    case TokenType::PLUS:
        return "PLUS";
    case TokenType::SLASH:
        return "SLASH";
    case TokenType::STAR:
        return "STAR";
    case TokenType::IDENTIFIER:
        return "IDENTIFIER";
    case TokenType::FSTRING:
        return "FSTRING";
    case TokenType::STRING:
        return "STRING";
    case TokenType::NUMBER:
        return "NUMBER";
    case TokenType::BREAK:
        return "BREAK";
    case TokenType::CLASS:
        return "CLASS";
    case TokenType::CONST:
        return "CONST";
    case TokenType::CONTINUE:
        return "CONTINUE";
    case TokenType::ELSE:
        return "ELSE";
    case TokenType::FOR:
        return "FOR";
    case TokenType::FUN:
        return "FUN";
    case TokenType::IF:
        return "IF";
    case TokenType::LET:
        return "LET";
    case TokenType::PRINT:
        return "PRINT";
    case TokenType::RETURN:
        return "RETURN";
    case TokenType::SUPER:
        return "SUPER";
    case TokenType::THIS:
        return "THIS";
    case TokenType::WHILE:
        return "WHILE";
    case TokenType::DOT_DOT:
        return "DOT_DOT";
    case TokenType::BY:
        return "BY";
    case TokenType::UNKNOWN:
        return "UNKNOWN";
    case TokenType::_EOF:
        return "EOF";
    case TokenType::_NULL:
        return "NULL";
    }

    return "UNKNOWN";
}
