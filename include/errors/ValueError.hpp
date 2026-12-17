

#ifndef ERRORS_VALUEERROR_HPP
#define ERRORS_VALUEERROR_HPP

// kroma
#include <errors/RuntimeError.hpp>

/**
 * @class ValueError
 * @brief Raised when a value is used with the wrong type or has an invalid content.
 */
class ValueError : public RuntimeError
{
public:
    explicit ValueError(const std::string &message, const int &line = 0, const int &column = 0)
        : RuntimeError(message, line, column) {}
};

#endif
