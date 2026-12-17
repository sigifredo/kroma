

#ifndef TEST_TESTRUN_HPP
#define TEST_TESTRUN_HPP

// kroma
#include <SourceRunner.hpp>

// std
#include <sstream>
#include <string>

/// Result of running a Kroma program in a test.
struct RunResult
{
    int code;
    std::string err;
    std::string out;
};

/// Runs `source` as a whole program and captures its output, diagnostics and exit code.
inline RunResult run(const std::string &source, const bool &debugAST = false)
{
    std::ostringstream out;
    std::ostringstream err;

    SourceRunner::Options opt;
    opt.debugAST = debugAST;

    SourceRunner runner(opt, &out, &err);
    const int code = runner.runSource(source, "test.kro");

    return RunResult{code, err.str(), out.str()};
}

#endif
