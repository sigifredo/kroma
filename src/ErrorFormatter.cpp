

// own
#include <ErrorFormatter.hpp>

// std
#include <sstream>

namespace
{
    /// Returns the 1-based line `number` of `source` (without its line terminator), or an empty string.
    std::string sourceLine(const std::string &source, const int &number)
    {
        std::istringstream stream(source);
        std::string line;

        for (int i = 1; std::getline(stream, line); ++i)
        {
            if (i == number)
            {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();

                return line;
            }
        }

        return "";
    }
}

std::string formatError(const KromaError &error, const std::string &source, const std::string &name)
{
    std::string result = name;

    if (error.line() > 0)
    {
        result += ":" + std::to_string(error.line());

        if (error.column() > 0)
            result += ":" + std::to_string(error.column());
    }

    result += std::string(": ") + KromaError::kindName(error.kind()) + ": " + error.message();

    if (error.line() > 0)
    {
        std::string line = sourceLine(source, error.line());

        if (!line.empty())
        {
            for (char &c : line)
            {
                if (c == '\t')
                    c = ' ';
            }

            const std::string gutter = std::to_string(error.line());
            const std::string blank(gutter.size(), ' ');

            result += "\n " + gutter + " | " + line;

            if (error.column() > 0)
                result += "\n " + blank + " | " + std::string(static_cast<size_t>(error.column() - 1), ' ') + "^";
        }
    }

    return result;
}
