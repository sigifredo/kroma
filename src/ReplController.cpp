

// own
#include <ReplController.hpp>

// kroma
#include <ASTPrinter.hpp>
#include <ErrorFormatter.hpp>
#include <Parser.hpp>
#include <Scanner.hpp>

ReplController::ReplController(std::ostream &out, std::ostream &err)
    : err_(&err),
      interpreter_(std::make_unique<Interpreter>(out, true)),
      out_(&out),
      showDebug_(false) {}

bool ReplController::isComplete(const std::string &command)
{
    Scanner scanner(command);
    const auto tokens = scanner.scanTokens();

    if (scanner.hadError())
        return true; // Let the real run report the error.

    int depth = 0;

    for (const auto &token : tokens)
    {
        switch (token.type())
        {
        case TokenType::LEFT_BRACE:
        case TokenType::LEFT_BRACKET:
        case TokenType::LEFT_PAREN:
            depth++;
            break;
        case TokenType::RIGHT_BRACE:
        case TokenType::RIGHT_BRACKET:
        case TokenType::RIGHT_PAREN:
            depth--;
            break;
        default:
            break;
        }
    }

    return depth <= 0;
}

void ReplController::onCommand(const std::string &command)
{
    if (command.empty())
        return;

    const std::string name = "<repl>";

    Scanner scanner(command);
    auto tokens = scanner.scanTokens();

    if (scanner.hadError())
    {
        for (const auto &error : scanner.errors())
            *err_ << formatError(error, command, name) << std::endl;

        return;
    }

    Parser parser(tokens);
    auto statements = parser.parse();

    if (parser.hadError())
    {
        for (const auto &error : parser.errors())
            *err_ << formatError(error, command, name) << std::endl;

        return;
    }

    if (showDebug_)
    {
        ASTPrinter printer;

        for (const auto &token : tokens)
            *out_ << token << std::endl;

        for (const auto &stmt : statements)
            *out_ << printer.print(stmt.get()) << std::endl;
    }

    try
    {
        interpreter_->interpret(statements);

        if (showDebug_)
            interpreter_->printVariables();
    }
    catch (const KromaError &error)
    {
        *err_ << formatError(error, command, name) << std::endl;
    }
    catch (const std::exception &error)
    {
        *err_ << name << ": Internal Error: " << error.what() << std::endl;
    }
}
