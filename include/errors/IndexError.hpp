

#ifndef ERRORS_INDEXERROR_HPP
#define ERRORS_INDEXERROR_HPP

// kroma
#include <errors/RuntimeError.hpp>

/**
 * @class IndexError
 * @brief Raised when a list index is outside the valid range.
 */
class IndexError : public RuntimeError
{
public:
    explicit IndexError(const std::string &message, const int &line = 0, const int &column = 0)
        : RuntimeError(message, line, column) {}
};

#endif
