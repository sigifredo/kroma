

// own
#include <FStringScanner.hpp>

// kroma
#include <errors/FStringError.hpp>
#include <Scanner.hpp>

std::vector<std::vector<Token>> FStringScanner::scanTokens()
{
    std::vector<std::vector<Token>> result;
    std::string buffer;
    int bufferLine = line();
    int bufferColumn = column();

    auto flushBuffer = [&]()
    {
        if (!buffer.empty())
        {
            result.push_back({Token(TokenType::STRING, buffer, Value(buffer), bufferLine, bufferColumn)});
            buffer.clear();
        }
    };

    while (!isAtEnd())
    {
        const int charLine = line();
        const int charColumn = column();
        const char c = advance();

        if (buffer.empty())
        {
            bufferLine = charLine;
            bufferColumn = charColumn;
        }

        if (c == '{' && peek() == '{')
        {
            advance();
            buffer += '{';
        }
        else if (c == '}' && peek() == '}')
        {
            advance();
            buffer += '}';
        }
        else if (c == '}')
        {
            throw FStringError("Single '}' in f-string; use '}}' for a literal brace.", charLine, charColumn);
        }
        else if (c == '{')
        {
            flushBuffer();

            const int exprLine = line();
            const int exprColumn = column();
            std::string expr;
            int depth = 1;

            while (!isAtEnd() && depth > 0)
            {
                const char inner = advance();

                if (inner == '{')
                    depth++;
                else if (inner == '}')
                    depth--;

                if (inner == '\n')
                    newLine();

                if (depth > 0)
                    expr += inner;
            }

            if (depth != 0)
                throw FStringError("Unbalanced braces in f-string.", charLine, charColumn);

            Scanner exprScanner(expr, exprLine, exprColumn);
            auto exprTokens = exprScanner.scanTokens();

            if (exprScanner.hadError())
                throw exprScanner.errors().front();

            if (!exprTokens.empty() && exprTokens.back().type() == TokenType::_EOF)
                exprTokens.pop_back();

            if (exprTokens.empty())
                throw FStringError("Empty expression in f-string.", charLine, charColumn);

            result.push_back(std::move(exprTokens));
        }
        else
        {
            if (c == '\n')
                newLine();

            buffer += c;
        }
    }

    flushBuffer();

    return result;
}
