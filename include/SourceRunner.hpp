

#ifndef SOURCERUNNER_HPP
#define SOURCERUNNER_HPP

// std
#include <iosfwd>
#include <string>

class SourceRunner
{
public:
    struct Options
    {
        bool debugTokens;
        bool debugAST;

        Options() : debugTokens(false), debugAST(false) {}
    };

    explicit SourceRunner(Options opt = Options{}, std::ostream *out = nullptr, std::ostream *err = nullptr);

    int runFile(const std::string &path);
    int runSource(const std::string &source);

private:
    Options opt_;
    std::ostream *out_;
    std::ostream *err_;

    static std::string readFileOrThrow(const std::string &path);
};

#endif