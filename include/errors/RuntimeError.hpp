

#ifndef ERRORS_RUNTIMEERROR_HPP
#define ERRORS_RUNTIMEERROR_HPP

// kroma
#include <errors/KromaError.hpp>

/**
 * @class RuntimeError
 * @brief Raised while executing a program (type errors, undefined variables, invalid operations).
 */
class RuntimeError : public KromaError
{
public:
    explicit RuntimeError(const std::string &message, const int &line = 0, const int &column = 0)
        : KromaError(Kind::Runtime, message, line, column) {}
};

#endif
