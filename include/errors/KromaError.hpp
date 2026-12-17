

#ifndef ERRORS_KROMAERROR_HPP
#define ERRORS_KROMAERROR_HPP

// std
#include <stdexcept>
#include <string>

/**
 * @class KromaError
 * @brief Base class of every error raised while scanning, parsing or running Kroma code.
 *
 * An error has a kind (lexical, syntax or runtime), a message and an optional
 * source location (1-based line and column; 0 means "unknown").
 */
class KromaError : public std::runtime_error
{
public:
    enum class Kind
    {
        Lexical,
        Syntax,
        Runtime
    };

    KromaError(const Kind &kind, const std::string &message, const int &line = 0, const int &column = 0)
        : std::runtime_error(format(kind, message, line, column)),
          column_(column),
          kind_(kind),
          line_(line),
          message_(message) {}

    int column() const noexcept;
    Kind kind() const noexcept;

    /// Human-readable name of the error kind ("Lexical Error", "Syntax Error", "Runtime Error").
    static const char *kindName(const Kind &kind) noexcept;

    int line() const noexcept;
    const std::string &message() const noexcept;

private:
    int column_;
    Kind kind_;
    int line_;
    std::string message_;

    static std::string format(const Kind &kind, const std::string &message, const int &line, const int &column);
};

inline int KromaError::column() const noexcept { return column_; }
inline KromaError::Kind KromaError::kind() const noexcept { return kind_; }
inline int KromaError::line() const noexcept { return line_; }
inline const std::string &KromaError::message() const noexcept { return message_; }

inline const char *KromaError::kindName(const Kind &kind) noexcept
{
    switch (kind)
    {
    case Kind::Lexical:
        return "Lexical Error";
    case Kind::Syntax:
        return "Syntax Error";
    case Kind::Runtime:
        return "Runtime Error";
    }

    return "Error";
}

inline std::string KromaError::format(const Kind &kind, const std::string &message, const int &line, const int &column)
{
    std::string result = std::string("[") + kindName(kind) + "] ";

    if (line > 0)
    {
        result += "line " + std::to_string(line);

        if (column > 0)
            result += ", column " + std::to_string(column);

        result += ": ";
    }

    return result + message;
}

#endif
