

#ifndef ERRORS_FSTRINGERROR_HPP
#define ERRORS_FSTRINGERROR_HPP

// kroma
#include <errors/ParseError.hpp>

/**
 * @class FStringError
 * @brief Raised for malformed f-strings (unbalanced braces, empty expressions, stray `}`).
 */
class FStringError : public ParseError
{
public:
    explicit FStringError(const std::string &message, const int &line = 0, const int &column = 0)
        : ParseError(message, line, column) {}
};

#endif
