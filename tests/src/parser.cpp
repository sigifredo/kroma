

// kroma
#include <ASTPrinter.hpp>
#include <Parser.hpp>
#include <Scanner.hpp>

// catch2
#include <catch2/catch_test_macros.hpp>

// std
#include <string>

namespace
{
    struct Parsed
    {
        std::string tree;
        std::vector<ParseError> errors;
    };

    Parsed parse(const std::string &source)
    {
        Scanner scanner(source);
        Parser parser(scanner.scanTokens());
        auto statements = parser.parse();

        ASTPrinter printer;
        std::string tree;

        for (const auto &stmt : statements)
            tree += (tree.empty() ? "" : " ") + printer.print(stmt.get());

        return Parsed{tree, parser.errors()};
    }

    std::string tree(const std::string &source)
    {
        const auto result = parse(source);
        REQUIRE(result.errors.empty());
        return result.tree;
    }
}

TEST_CASE("Parser: arithmetic precedence and associativity", "[Parser]")
{
    REQUIRE(tree("1 + 2 * 3;") == "(expr [binary [literal 1] + [binary [literal 2] * [literal 3]]])");
    REQUIRE(tree("1 - 2 - 3;") == "(expr [binary [binary [literal 1] - [literal 2]] - [literal 3]])");
    REQUIRE(tree("(1 + 2) * 3;") == "(expr [binary [group [binary [literal 1] + [literal 2]]] * [literal 3]])");
    REQUIRE(tree("7 % 3 * 2;") == "(expr [binary [binary [literal 7] % [literal 3]] * [literal 2]])");
}

TEST_CASE("Parser: comparison, equality and logic precedence", "[Parser]")
{
    REQUIRE(tree("a < 1 == b;") == "(expr [binary [binary a < [literal 1]] == b])");
    REQUIRE(tree("a or b and c;") == "(expr [logical a or [logical b and c]])");
    REQUIRE(tree("!a == b;") == "(expr [binary [unary ! a] == b])");
}

TEST_CASE("Parser: literals", "[Parser]")
{
    REQUIRE(tree("true; false; null;") == "(expr [literal true]) (expr [literal false]) (expr [literal null])");
}

TEST_CASE("Parser: ranges, lists and indexing", "[Parser]")
{
    REQUIRE(tree("1..10 by 2;") == "(expr [range [literal 1] .. [literal 10] by [literal 2]])");
    REQUIRE(tree("[1, 2];") == "(expr [list [literal 1] [literal 2]])");
    REQUIRE(tree("a[0][1];") == "(expr [index [index a [literal 0]] [literal 1]])");
}

TEST_CASE("Parser: assignment targets", "[Parser]")
{
    REQUIRE(tree("a = b = 1;") == "(expr [assign a = [assign b = [literal 1]]])");
    REQUIRE(tree("a[0] = 1;") == "(expr [set-index a [literal 0] = [literal 1]])");
    REQUIRE(tree("a[0][1] = 2;") == "(expr [set-index [index a [literal 0]] [literal 1] = [literal 2]])");

    const auto bad = parse("1 = 2;");
    REQUIRE(bad.errors.size() == 1);
    REQUIRE(bad.errors[0].message().find("Invalid assignment target") == 0);
}

TEST_CASE("Parser: declarations", "[Parser]")
{
    REQUIRE(tree("let a = 1; const b; let c;") == "(let a = [literal 1]) (const b) (let c)");
}

TEST_CASE("Parser: if, else and else if", "[Parser]")
{
    REQUIRE(tree("if (a) print 1; else print 2;") == "(if a (print [literal 1]) (print [literal 2]))");
    REQUIRE(tree("if (a) { print 1; } else if (b) { print 2; } else { print 3; }") ==
            "(if a (block (print [literal 1])) (if b (block (print [literal 2])) (block (print [literal 3]))))");
}

TEST_CASE("Parser: f-strings", "[Parser]")
{
    REQUIRE(tree("f\"a{1 + 2}b\";") == "(expr [fstring [literal \"a\"] [binary [literal 1] + [literal 2]] [literal \"b\"]])");
}

TEST_CASE("Parser: f-string expression with leftover tokens is an error", "[Parser]")
{
    const auto result = parse("f\"{1 2}\";");

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors[0].line() == 1);
}

TEST_CASE("Parser: errors carry the location of the offending token", "[Parser]")
{
    const auto result = parse("let a = 1\nlet b = 2;");

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors[0].kind() == KromaError::Kind::Syntax);
    REQUIRE(result.errors[0].line() == 2);
    REQUIRE(result.errors[0].column() == 1);
    REQUIRE(result.errors[0].message().find("Expected ';'") == 0);
}

TEST_CASE("Parser: reports several errors and recovers between statements", "[Parser]")
{
    const auto result = parse("let = 1;\nprint 2;\nprint ;");

    REQUIRE(result.errors.size() == 2);
    REQUIRE(result.tree == "(print [literal 2])");
}

TEST_CASE("Parser: unsupported constructs give one clear error and are skipped as a whole", "[Parser]")
{
    const auto fn = parse("fun f(a) { print a; print a; }\nprint 1;");

    REQUIRE(fn.errors.size() == 1);
    REQUIRE(fn.errors[0].message().find("Functions are not supported yet") == 0);
    REQUIRE(fn.tree == "(print [literal 1])");

    const auto loop = parse("while (true) { print 1; }\nprint 2;");

    REQUIRE(loop.errors.size() == 1);
    REQUIRE(loop.tree == "(print [literal 2])");

    REQUIRE(parse("class A { }").errors.size() == 1);
    REQUIRE(parse("for (;;) { }").errors.size() == 1);
    REQUIRE(parse("return 1;").errors.size() == 1);
    REQUIRE(parse("break;").errors.size() == 1);
    REQUIRE(parse("continue;").errors.size() == 1);
}

TEST_CASE("Parser: a declaration is not a valid body of an if without braces", "[Parser]")
{
    REQUIRE(parse("if (a) let b = 1;").errors.size() == 1);
}

TEST_CASE("Parser: unterminated block", "[Parser]")
{
    const auto result = parse("{ print 1;");

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors[0].message().find("Expected '}'") == 0);
}
