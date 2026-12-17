

// own
#include <Scanner.hpp>

// std
#include <cerrno>
#include <cmath>
#include <cstdlib>

namespace
{
    bool isDigit(const char &c)
    {
        return c >= '0' && c <= '9';
    }

    // Bytes >= 0x80 belong to UTF-8 sequences, so they are accepted inside identifiers.
    bool isIdentifierStart(const char &c)
    {
        const unsigned char u = static_cast<unsigned char>(c);
        return (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '_' || u >= 0x80;
    }

    bool isIdentifierPart(const char &c)
    {
        return isIdentifierStart(c) || isDigit(c);
    }

    bool isWhitespace(const char &c)
    {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
    }
}

std::vector<Token> Scanner::scanTokens()
{
    while (!isAtEnd())
        scanToken();

    startLine_ = line();
    startColumn_ = column();
    addToken(TokenType::_EOF, "", Value());

    return tokens_;
}

void Scanner::addToken(const TokenType &type, const std::string &lexeme, const Value &value)
{
    tokens_.emplace_back(type, lexeme, value, startLine_, startColumn_);
}

void Scanner::error(const std::string &message, const int &line, const int &column)
{
    errors_.emplace_back(message, line, column);
}

void Scanner::scanIdentifier(const char &firstChar)
{
    std::string value(1, firstChar);

    while (!isAtEnd() && isIdentifierPart(peek()))
        value += advance();

    if (auto type = matchToken(value))
        addToken(type.value(), value, Value());
    else
        addToken(TokenType::IDENTIFIER, value, Value(value));
}

void Scanner::scanNumber(const char &firstDigit)
{
    std::string value(1, firstDigit);

    auto consumeDigits = [&]()
    {
        while (!isAtEnd() && isDigit(peek()))
            value += advance();
    };

    consumeDigits();

    // Fractional part: only if a digit follows the dot (so `1..3` is a range).
    if (peek() == '.' && isDigit(peekNext()))
    {
        value += advance();
        consumeDigits();
    }

    // Exponent: `e` or `E`, an optional sign and at least one digit.
    if (peek() == 'e' || peek() == 'E')
    {
        const bool signedExponent = (peekNext() == '+' || peekNext() == '-');
        const size_t digitPos = current() + (signedExponent ? 2 : 1);

        if (digitPos < source().size() && isDigit(source()[digitPos]))
        {
            value += advance();

            if (signedExponent)
                value += advance();

            consumeDigits();
        }
    }

    errno = 0;
    const double number = std::strtod(value.c_str(), nullptr);

    if (errno == ERANGE && std::isinf(number))
    {
        error("Number literal '" + value + "' is out of range.", startLine_, startColumn_);
        return;
    }

    addToken(TokenType::NUMBER, value, Value(number));
}

void Scanner::scanString(const char &delimiter, const bool &isFString)
{
    std::string value;
    const int stringLine = startLine_;
    const int stringColumn = startColumn_;

    while (!isAtEnd())
    {
        const char c = advance();

        if (c == delimiter)
        {
            addToken(isFString ? TokenType::FSTRING : TokenType::STRING, value, Value(value));
            return;
        }

        if (c == '\\')
        {
            if (isAtEnd())
                break;

            const int escapeLine = line();
            const int escapeColumn = column() - 1;
            const char next = advance();

            switch (next)
            {
            case 'n':
                value += '\n';
                break;
            case 't':
                value += '\t';
                break;
            case 'r':
                value += '\r';
                break;
            case '0':
                value += '\0';
                break;
            case '"':
                value += '"';
                break;
            case '\'':
                value += '\'';
                break;
            case '\\':
                value += '\\';
                break;
            case '\n':
                newLine();
                break;
            default:
                error(std::string("Unknown escape sequence '\\") + next + "'.", escapeLine, escapeColumn);
                break;
            }
        }
        else if (c == '\n')
        {
            newLine();
            error("Unterminated string: strings cannot span several lines.", stringLine, stringColumn);
            return;
        }
        else
        {
            value += c;
        }
    }

    error("Unterminated string.", stringLine, stringColumn);
}

void Scanner::scanToken()
{
    startLine_ = line();
    startColumn_ = column();

    const char c = advance();

    if (isWhitespace(c))
    {
        if (c == '\n')
            newLine();

        return;
    }

    if (c == '#')
    {
        while (!isAtEnd() && peek() != '\n')
            advance();

        return;
    }

    if (c == '"' || c == '\'')
    {
        scanString(c, false);
        return;
    }

    if (isDigit(c))
    {
        scanNumber(c);
        return;
    }

    if (c == 'f' && (peek() == '\'' || peek() == '"'))
    {
        scanString(advance(), true);
        return;
    }

    if (isIdentifierStart(c))
    {
        scanIdentifier(c);
        return;
    }

    const std::string twoChar = std::string(1, c) + peek();

    if (auto type = matchToken(twoChar))
    {
        advance();
        addToken(type.value(), twoChar, Value());
        return;
    }

    const std::string oneChar(1, c);

    if (auto type = matchToken(oneChar))
    {
        addToken(type.value(), oneChar, Value());
        return;
    }

    error("Unknown character '" + oneChar + "'.", startLine_, startColumn_);
}
