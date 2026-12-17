

#ifndef ERRORS_SCANERROR_HPP
#define ERRORS_SCANERROR_HPP

// kroma
#include <errors/KromaError.hpp>

/**
 * @class ScanError
 * @brief Raised by the scanner for malformed source text (unknown characters, unterminated strings, bad escapes).
 */
class ScanError : public KromaError
{
public:
    explicit ScanError(const std::string &message, const int &line = 0, const int &column = 0)
        : KromaError(Kind::Lexical, message, line, column) {}
};

#endif
