

#ifndef SCANNER_HPP
#define SCANNER_HPP

// kroma
#include <BaseScanner.hpp>
#include <errors/ScanError.hpp>

// std
#include <vector>

/**
 * @class Scanner
 * @brief Converts Kroma source text into tokens.
 *
 * Lexical problems (unknown characters, unterminated strings, bad escapes, malformed
 * numbers) do not stop the scan: they are collected and available through `errors()`.
 */
class Scanner : public BaseScanner
{
public:
    /**
     * @param src Source text.
     * @param line Line where `src` starts in the original file (1-based).
     * @param column Column where `src` starts in its line (1-based).
     */
    explicit Scanner(const std::string &src, const int &line = 1, const int &column = 1) : BaseScanner(src, line, column) {}

    /// Lexical errors found by `scanTokens()`.
    const std::vector<ScanError> &errors() const;

    /// True if `scanTokens()` found at least one lexical error.
    bool hadError() const;

    /// Scans the whole source. The result always ends with an `_EOF` token.
    std::vector<Token> scanTokens();

private:
    int startColumn_ = 1;
    int startLine_ = 1;
    std::vector<ScanError> errors_;
    std::vector<Token> tokens_;

    void addToken(const TokenType &type, const std::string &lexeme, const Value &value);
    void error(const std::string &message, const int &line, const int &column);
    void scanIdentifier(const char &firstChar);
    void scanNumber(const char &firstDigit);
    void scanString(const char &delimiter, const bool &isFString);
    void scanToken();
};

inline const std::vector<ScanError> &Scanner::errors() const { return errors_; }
inline bool Scanner::hadError() const { return !errors_.empty(); }

#endif
