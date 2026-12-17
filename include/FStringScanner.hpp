

#ifndef FSTRINGSCANNER_HPP
#define FSTRINGSCANNER_HPP

// kroma
#include <BaseScanner.hpp>

// std
#include <vector>

/**
 * @class FStringScanner
 * @brief Splits the content of an f-string into literal text and embedded expressions.
 *
 * Every element of the result is either a single `STRING` token (literal text) or the
 * token list of an expression found between braces. `{{` and `}}` produce literal braces.
 */
class FStringScanner : public BaseScanner
{
public:
    /**
     * @param src Raw content of the f-string (without the `f"` prefix and the closing quote).
     * @param line Line where the content starts in the original file (1-based).
     * @param column Column where the content starts in its line (1-based).
     * @throws FStringError for unbalanced braces, empty expressions or a stray `}`.
     */
    explicit FStringScanner(const std::string &src, const int &line = 1, const int &column = 1) : BaseScanner(src, line, column) {}

    std::vector<std::vector<Token>> scanTokens();
};

#endif
