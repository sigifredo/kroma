

// own
#include <SourceRunner.hpp>

// kroma
#include <ASTPrinter.hpp>
#include <ErrorFormatter.hpp>
#include <ExitCode.hpp>
#include <Interpreter.hpp>
#include <Parser.hpp>
#include <Scanner.hpp>

// std
#include <fstream>
#include <iostream>
#include <sstream>

SourceRunner::SourceRunner(Options opt, std::ostream *out, std::ostream *err)
    : err_(err ? err : &std::cerr), opt_(opt), out_(out ? out : &std::cout) {}

int SourceRunner::runFile(const std::string &path)
{
    std::string source;

    if (!readFile(path, source))
    {
        *err_ << "Cannot open file: " << path << "\n";
        return ExitNoInput;
    }

    return runSource(source, path);
}

int SourceRunner::runSource(const std::string &source, const std::string &name)
{
    Scanner scanner(source);
    auto tokens = scanner.scanTokens();

    if (scanner.hadError())
    {
        for (const auto &error : scanner.errors())
            *err_ << formatError(error, source, name) << "\n";

        return ExitSyntaxError;
    }

    if (opt_.debugTokens)
    {
        for (const auto &token : tokens)
            *out_ << token << "\n";
    }

    Parser parser(tokens);
    auto statements = parser.parse();

    if (parser.hadError())
    {
        for (const auto &error : parser.errors())
            *err_ << formatError(error, source, name) << "\n";

        return ExitSyntaxError;
    }

    if (opt_.debugAST)
    {
        ASTPrinter printer;

        for (const auto &stmt : statements)
            *out_ << printer.print(stmt.get()) << "\n";
    }

    Interpreter interpreter(*out_);

    try
    {
        interpreter.interpret(statements);
    }
    catch (const KromaError &error)
    {
        *err_ << formatError(error, source, name) << "\n";
        return ExitRuntimeError;
    }
    catch (const std::exception &error)
    {
        *err_ << name << ": Internal Error: " << error.what() << "\n";
        return ExitRuntimeError;
    }

    return ExitOk;
}

bool SourceRunner::readFile(const std::string &path, std::string &content)
{
    std::ifstream in(path, std::ios::binary);

    if (!in)
        return false;

    std::ostringstream ss;
    ss << in.rdbuf();
    content = ss.str();

    return true;
}
