

#ifndef SOURCERUNNER_HPP
#define SOURCERUNNER_HPP

// std
#include <iosfwd>
#include <string>

/**
 * @class SourceRunner
 * @brief Runs a whole Kroma program: scan, parse and interpret.
 *
 * Program output goes to `out`; diagnostics go to `err`. Nothing runs if the source has
 * lexical or syntax errors.
 */
class SourceRunner
{
public:
    struct Options
    {
        bool debugTokens;
        bool debugAST;

        Options() : debugTokens(false), debugAST(false) {}
    };

    /// @param out Stream for program output (default: `std::cout`).
    /// @param err Stream for diagnostics (default: `std::cerr`).
    explicit SourceRunner(Options opt = Options{}, std::ostream *out = nullptr, std::ostream *err = nullptr);

    /// Runs the file at `path`. Returns an exit code from `ExitCode.hpp`.
    int runFile(const std::string &path);

    /// Runs `source`; `name` is used in diagnostics. Returns an exit code from `ExitCode.hpp`.
    int runSource(const std::string &source, const std::string &name = "<input>");

private:
    Options opt_;
    std::ostream *out_;
    std::ostream *err_;

    static bool readFile(const std::string &path, std::string &content);
};

#endif
