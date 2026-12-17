

#ifndef ERRORS_PARSEERROR_HPP
#define ERRORS_PARSEERROR_HPP

// kroma
#include <errors/KromaError.hpp>

/**
 * @class ParseError
 * @brief Raised by the parser for syntax errors.
 */
class ParseError : public KromaError
{
public:
    explicit ParseError(const std::string &message, const int &line = 0, const int &column = 0)
        : KromaError(Kind::Syntax, message, line, column) {}
};

#endif
