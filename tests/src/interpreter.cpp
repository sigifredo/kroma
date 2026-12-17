

// kroma
#include <TestRun.hpp>

// catch2
#include <catch2/catch_test_macros.hpp>

namespace
{
    std::string output(const std::string &source)
    {
        const auto result = run(source);
        INFO(result.err);
        REQUIRE(result.code == 0);
        return result.out;
    }

    RunResult failure(const std::string &source, const int &code)
    {
        const auto result = run(source);
        REQUIRE(result.code == code);
        REQUIRE(result.out.empty());
        return result;
    }
}

TEST_CASE("Interpreter: boolean literals are booleans", "[Interpreter]")
{
    REQUIRE(output("print true; print false;") == "true\nfalse\n");
    REQUIRE(output("if (false) { print \"then\"; } else { print \"else\"; }") == "else\n");
    REQUIRE(output("if (true) print \"then\"; else print \"else\";") == "then\n");
    REQUIRE(output("print true == 1;") == "false\n");
}

TEST_CASE("Interpreter: grouping", "[Interpreter]")
{
    REQUIRE(output("print (1 + 2) * 3;") == "9\n");
    REQUIRE(output("print ((2));") == "2\n");
}

TEST_CASE("Interpreter: arithmetic", "[Interpreter]")
{
    REQUIRE(output("print 1 + 2 * 3 - 4 / 2;") == "5\n");
    REQUIRE(output("print \"ab\" + \"cd\";") == "abcd\n");
    REQUIRE(output("print -(2 + 3);") == "-5\n");
    REQUIRE(output("print 10 % 3; print -7 % 3; print 7 % -3; print 5.5 % 2;") == "1\n2\n-2\n1.5\n");
}

TEST_CASE("Interpreter: comparisons", "[Interpreter]")
{
    REQUIRE(output("print 1 == 1; print 1 != 1; print 1 != 2;") == "true\nfalse\ntrue\n");
    REQUIRE(output("print 1 < 2; print 2 <= 2; print 3 > 4; print 4 >= 5;") == "true\ntrue\nfalse\nfalse\n");
    REQUIRE(output("print \"a\" < \"b\"; print \"b\" <= \"a\"; print \"x\" == \"x\";") == "true\nfalse\ntrue\n");
    REQUIRE(output("print null == null; print null == false; print \"1\" == 1;") == "true\nfalse\nfalse\n");
    REQUIRE(output("print [1, [2]] == [1, [2]]; print [1] == [2];") == "true\nfalse\n");
}

TEST_CASE("Interpreter: truthiness is the same everywhere", "[Interpreter]")
{
    REQUIRE(output("print !null; print !false; print !0; print !\"\"; print ![];") == "true\ntrue\nfalse\nfalse\nfalse\n");
    REQUIRE(output("if (0) print \"zero is truthy\";") == "zero is truthy\n");
    REQUIRE(output("if (null) print \"no\"; else print \"null is falsy\";") == "null is falsy\n");
}

TEST_CASE("Interpreter: logical operators return an operand", "[Interpreter]")
{
    REQUIRE(output("print true and 1; print false and 1; print null or \"x\"; print 1 or 2;") == "1\nfalse\nx\n1\n");
}

TEST_CASE("Interpreter: and/or short-circuit", "[Interpreter]")
{
    REQUIRE(output("let a = 0; false and (a = 1); true or (a = 2); print a;") == "0\n");
}

TEST_CASE("Interpreter: variables and scopes", "[Interpreter]")
{
    REQUIRE(output("let a = 1; { let a = 2; print a; } print a;") == "2\n1\n");
    REQUIRE(output("let a = 1; { a = 2; } print a;") == "2\n");
    REQUIRE(output("let a; print a;") == "null\n");
}

TEST_CASE("Interpreter: constants cannot be reassigned", "[Interpreter]")
{
    const auto result = failure("const c = 1; c = 2;", 70);
    REQUIRE(result.err.find("Cannot reassign constant 'c'") != std::string::npos);
}

TEST_CASE("Interpreter: else-if chains", "[Interpreter]")
{
    const std::string chain = "let x = 2; if (x == 1) print \"one\"; else if (x == 2) print \"two\"; else print \"other\";";
    REQUIRE(output(chain) == "two\n");
}

TEST_CASE("Interpreter: number formatting", "[Interpreter]")
{
    REQUIRE(output("print 0.1 + 0.2;") == "0.3\n");
    REQUIRE(output("print 1 / 3;") == "0.333333333333333\n");
    REQUIRE(output("print 0.0000001;") == "1e-07\n");
    REQUIRE(output("print 3.0; print 1e3; print 100000;") == "3\n1000\n100000\n");
}

TEST_CASE("Interpreter: f-strings", "[Interpreter]")
{
    REQUIRE(output("let n = \"Ana\"; print f\"Hi {n}, 1+1={1 + 1}\";") == "Hi Ana, 1+1=2\n");
    REQUIRE(output("print f\"{{braces}} {1}\";") == "{braces} 1\n");
    REQUIRE(output("print f\"{'a' + 'b'}\";") == "ab\n");
}

TEST_CASE("Interpreter: lists", "[Interpreter]")
{
    REQUIRE(output("let l = [10, 20, 30]; print l[0]; print l[-1]; print l[-3];") == "10\n30\n10\n");
    REQUIRE(output("print [1, [2, 3]];") == "[1, [2, 3]]\n");
}

TEST_CASE("Interpreter: index assignment mutates the shared list", "[Interpreter]")
{
    REQUIRE(output("let a = [1, 2, 3]; a[1] = 9; print a;") == "[1, 9, 3]\n");
    REQUIRE(output("let a = [1, 2]; let b = a; b[0] = 7; print a;") == "[7, 2]\n");
    REQUIRE(output("let a = [[1, 2], [3]]; a[0][1] = 5; print a;") == "[[1, 5], [3]]\n");
    REQUIRE(output("let a = [1, 2]; a[-1] = 4; print a; print (a[0] = 6);") == "[1, 4]\n6\n");
}

TEST_CASE("Interpreter: index errors", "[Interpreter]")
{
    for (const char *source : {"print [1, 2, 3][3];", "print [1, 2, 3][-4];", "print [1, 2, 3][-7];", "print [][0];", "let a = [1]; a[5] = 1;"})
    {
        const auto result = run(source);
        INFO(source);
        REQUIRE(result.code == 70);
        REQUIRE(result.err.find("out of range") != std::string::npos);
    }

    REQUIRE(run("print [1][0.5];").err.find("must be an integer") != std::string::npos);
    REQUIRE(run("print [1][\"a\"];").err.find("must be a number") != std::string::npos);
    REQUIRE(run("print 5[0];").err.find("Only lists can be indexed") != std::string::npos);
    REQUIRE(run("let s = 1; s[0] = 2;").err.find("Only lists support index assignment") != std::string::npos);
}

TEST_CASE("Interpreter: ranges", "[Interpreter]")
{
    REQUIRE(output("print 1..5;") == "[1, 2, 3, 4, 5]\n");
    REQUIRE(output("print 1..10 by 4;") == "[1, 5, 9]\n");
    REQUIRE(output("print 5..1 by -2;") == "[5, 3, 1]\n");
    REQUIRE(output("print 0..1 by 0.25;") == "[0, 0.25, 0.5, 0.75, 1]\n");
    REQUIRE(output("print 3..3;") == "[3]\n");
}

TEST_CASE("Interpreter: range errors", "[Interpreter]")
{
    REQUIRE(run("print 1..5 by 0;").err.find("cannot be zero") != std::string::npos);
    REQUIRE(run("print 1..5 by -1;").err.find("must point towards the end") != std::string::npos);
    REQUIRE(run("print 1..100000000;").err.find("Range too large") != std::string::npos);
    REQUIRE(run("print \"a\"..5;").err.find("Range start must be a number") != std::string::npos);
}

TEST_CASE("Interpreter: type errors name the operator and the types", "[Interpreter]")
{
    REQUIRE(run("print 1 + \"a\";").err.find("Operands of '+' must be two numbers or two strings, got number and string") != std::string::npos);
    REQUIRE(run("print \"a\" * 2;").err.find("Operands of '*' must be numbers") != std::string::npos);
    REQUIRE(run("print 1 < \"a\";").err.find("Operands of '<' must be two numbers or two strings") != std::string::npos);
    REQUIRE(run("print -\"a\";").err.find("Operand of '-' must be a number") != std::string::npos);
    REQUIRE(run("print 1 / 0;").err.find("Division by zero") != std::string::npos);
    REQUIRE(run("print 1 % 0;").err.find("Modulo by zero") != std::string::npos);
}

TEST_CASE("Interpreter: runtime errors stop the program and give exit code 70", "[Interpreter]")
{
    const auto result = run("print 1; print x; print 2;");

    REQUIRE(result.code == 70);
    REQUIRE(result.out == "1\n");
    REQUIRE(result.err.find("test.kro:1:16: Runtime Error: Undefined variable 'x'.") == 0);
}

TEST_CASE("Interpreter: syntax errors run nothing and give exit code 65", "[Interpreter]")
{
    const auto result = run("print 1;\nlet a = ;\nprint 2;");

    REQUIRE(result.code == 65);
    REQUIRE(result.out.empty());
    REQUIRE(result.err.find("test.kro:2:9: Syntax Error: Expected an expression (found ';')") == 0);
}

TEST_CASE("Interpreter: lexical errors give exit code 65", "[Interpreter]")
{
    const auto result = run("print 1 $ 2;");

    REQUIRE(result.code == 65);
    REQUIRE(result.err.find("Lexical Error: Unknown character '$'") != std::string::npos);
}

TEST_CASE("Interpreter: unsupported features report an error instead of misbehaving", "[Interpreter]")
{
    REQUIRE(run("f(1);").err.find("Function calls are not supported yet") != std::string::npos);
    REQUIRE(run("let a = 1; print a.b;").err.find("Property access is not supported yet") != std::string::npos);
    REQUIRE(run("fun f() { }").err.find("Functions are not supported yet") != std::string::npos);
}

TEST_CASE("Interpreter: comments and UTF-8 identifiers", "[Interpreter]")
{
    REQUIRE(output("# hello\nlet año = 3; # trailing\nprint año;") == "3\n");
}

TEST_CASE("Interpreter: -d prints the syntax tree", "[Interpreter]")
{
    const auto result = run("let a = 1;", true);

    REQUIRE(result.out.find("(let a = [literal 1])") != std::string::npos);
}

TEST_CASE("Interpreter: self-referencing lists print without overflowing the stack", "[Interpreter]")
{
    const auto result = run("let a = [1]; a[0] = a; print a; a[0] = null;"); // The cycle is broken at the end: lists are reference counted.

    REQUIRE(result.code == 0);
    REQUIRE(result.out.find("[...]") != std::string::npos);
}
