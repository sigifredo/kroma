

// kroma
#include <Scanner.hpp>

// catch2
#include <catch2/catch_test_macros.hpp>

// std
#include <vector>

namespace
{
    std::vector<TokenType> types(const std::string &source)
    {
        Scanner scanner(source);
        std::vector<TokenType> result;

        for (const auto &token : scanner.scanTokens())
            result.push_back(token.type());

        return result;
    }
}

TEST_CASE("Scanner: single and double character tokens", "[Scanner]")
{
    const auto t = types("( ) { } [ ] , . ; - + % / * ! != = == > >= < <= ..");

    const std::vector<TokenType> expected = {
        TokenType::LEFT_PAREN, TokenType::RIGHT_PAREN, TokenType::LEFT_BRACE, TokenType::RIGHT_BRACE,
        TokenType::LEFT_BRACKET, TokenType::RIGHT_BRACKET, TokenType::COMMA, TokenType::DOT,
        TokenType::SEMICOLON, TokenType::MINUS, TokenType::PLUS, TokenType::PERCENT, TokenType::SLASH,
        TokenType::STAR, TokenType::BANG, TokenType::BANG_EQUAL, TokenType::EQUAL, TokenType::EQUAL_EQUAL,
        TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL,
        TokenType::DOT_DOT, TokenType::_EOF};

    REQUIRE(t == expected);
}

TEST_CASE("Scanner: keywords and identifiers", "[Scanner]")
{
    const auto t = types("let const print if else true false null and or by while break continue name _x1");

    REQUIRE(t[0] == TokenType::LET);
    REQUIRE(t[1] == TokenType::CONST);
    REQUIRE(t[2] == TokenType::PRINT);
    REQUIRE(t[5] == TokenType::TRUE);
    REQUIRE(t[7] == TokenType::_NULL);
    REQUIRE(t[10] == TokenType::BY);
    REQUIRE(t[11] == TokenType::WHILE);
    REQUIRE(t[12] == TokenType::BREAK);
    REQUIRE(t[13] == TokenType::CONTINUE);
    REQUIRE(t[14] == TokenType::IDENTIFIER);
    REQUIRE(t[15] == TokenType::IDENTIFIER);
}

TEST_CASE("Scanner: numbers", "[Scanner]")
{
    Scanner scanner("42 3.14 1e3 2.5E-2 1e+2 7..9");
    const auto tokens = scanner.scanTokens();

    REQUIRE(tokens[0].literal().asNumber() == 42);
    REQUIRE(tokens[1].literal().asNumber() == 3.14);
    REQUIRE(tokens[2].literal().asNumber() == 1000);
    REQUIRE(tokens[3].literal().asNumber() == 0.025);
    REQUIRE(tokens[4].literal().asNumber() == 100);

    // `7..9` is a range, not the number `7.` followed by `.9`.
    REQUIRE(tokens[5].literal().asNumber() == 7);
    REQUIRE(tokens[6].type() == TokenType::DOT_DOT);
    REQUIRE(tokens[7].literal().asNumber() == 9);
    REQUIRE_FALSE(scanner.hadError());
}

TEST_CASE("Scanner: an `e` that is not an exponent stays an identifier", "[Scanner]")
{
    const auto t = types("3e");

    REQUIRE(t[0] == TokenType::NUMBER);
    REQUIRE(t[1] == TokenType::IDENTIFIER);
}

TEST_CASE("Scanner: strings and escapes", "[Scanner]")
{
    Scanner scanner(R"("a\tb\n" 'it\'s' "q\"q" f"x{y}")");
    const auto tokens = scanner.scanTokens();

    REQUIRE(tokens[0].literal().asString() == "a\tb\n");
    REQUIRE(tokens[1].literal().asString() == "it's");
    REQUIRE(tokens[2].literal().asString() == "q\"q");
    REQUIRE(tokens[3].type() == TokenType::FSTRING);
    REQUIRE(tokens[3].literal().asString() == "x{y}");
    REQUIRE_FALSE(scanner.hadError());
}

TEST_CASE("Scanner: comments are ignored", "[Scanner]")
{
    const auto t = types("# only a comment\nlet # trailing\nx");

    REQUIRE(t == std::vector<TokenType>{TokenType::LET, TokenType::IDENTIFIER, TokenType::_EOF});
}

TEST_CASE("Scanner: identifiers may contain UTF-8", "[Scanner]")
{
    Scanner scanner("let año = 1;");
    const auto tokens = scanner.scanTokens();

    REQUIRE_FALSE(scanner.hadError());
    REQUIRE(tokens[1].type() == TokenType::IDENTIFIER);
    REQUIRE(tokens[1].lexeme() == "año");
}

TEST_CASE("Scanner: tokens carry line and column", "[Scanner]")
{
    Scanner scanner("let a\n  = 1;");
    const auto tokens = scanner.scanTokens();

    REQUIRE(tokens[0].line() == 1);
    REQUIRE(tokens[0].column() == 1);
    REQUIRE(tokens[1].line() == 1);
    REQUIRE(tokens[1].column() == 5);
    REQUIRE(tokens[2].line() == 2);
    REQUIRE(tokens[2].column() == 3);
    REQUIRE(tokens[3].column() == 5);
}

TEST_CASE("Scanner: lexical errors are collected with their location", "[Scanner]")
{
    Scanner scanner("let a = 1 $ 2;\n\"open");
    scanner.scanTokens();

    REQUIRE(scanner.hadError());
    REQUIRE(scanner.errors().size() == 2);
    REQUIRE(scanner.errors()[0].kind() == KromaError::Kind::Lexical);
    REQUIRE(scanner.errors()[0].line() == 1);
    REQUIRE(scanner.errors()[0].column() == 11);
    REQUIRE(scanner.errors()[1].line() == 2);
    REQUIRE(scanner.errors()[1].column() == 1);
}

TEST_CASE("Scanner: unknown escape sequences are errors", "[Scanner]")
{
    Scanner scanner(R"("a\qb")");
    scanner.scanTokens();

    REQUIRE(scanner.hadError());
}

TEST_CASE("Scanner: out-of-range numbers are errors", "[Scanner]")
{
    Scanner scanner("1e999");
    scanner.scanTokens();

    REQUIRE(scanner.hadError());
}
