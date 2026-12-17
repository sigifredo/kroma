

// kroma
#include <ErrorFormatter.hpp>
#include <errors/FStringError.hpp>
#include <errors/IndexError.hpp>
#include <errors/ParseError.hpp>
#include <errors/RuntimeError.hpp>
#include <errors/ScanError.hpp>
#include <errors/ValueError.hpp>

// catch2
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Errors: every error derives from KromaError with the right kind", "[Errors]")
{
    REQUIRE(ScanError("m").kind() == KromaError::Kind::Lexical);
    REQUIRE(ParseError("m").kind() == KromaError::Kind::Syntax);
    REQUIRE(FStringError("m").kind() == KromaError::Kind::Syntax);
    REQUIRE(RuntimeError("m").kind() == KromaError::Kind::Runtime);
    REQUIRE(ValueError("m").kind() == KromaError::Kind::Runtime);
    REQUIRE(IndexError("m").kind() == KromaError::Kind::Runtime);
}

TEST_CASE("Errors: value and index errors can be caught as RuntimeError", "[Errors]")
{
    REQUIRE_THROWS_AS(throw ValueError("m"), RuntimeError);
    REQUIRE_THROWS_AS(throw IndexError("m"), RuntimeError);
    REQUIRE_THROWS_AS(throw FStringError("m"), ParseError);
    REQUIRE_THROWS_AS(throw ParseError("m"), KromaError);
    REQUIRE_THROWS_AS(throw ParseError("m"), std::runtime_error);
}

TEST_CASE("Errors: location and message", "[Errors]")
{
    const RuntimeError error("boom", 3, 7);

    REQUIRE(error.message() == "boom");
    REQUIRE(error.line() == 3);
    REQUIRE(error.column() == 7);
    REQUIRE(std::string(error.what()) == "[Runtime Error] line 3, column 7: boom");
    REQUIRE(std::string(RuntimeError("boom").what()) == "[Runtime Error] boom");
}

TEST_CASE("ErrorFormatter: shows the location, the source line and a caret", "[ErrorFormatter]")
{
    const ParseError error("Expected ';'", 2, 5);
    const std::string text = formatError(error, "let a = 1;\nlet b\nlet c = 3;", "prog.kro");

    REQUIRE(text == "prog.kro:2:5: Syntax Error: Expected ';'\n 2 | let b\n   |     ^");
}

TEST_CASE("ErrorFormatter: errors without a location only show the message", "[ErrorFormatter]")
{
    REQUIRE(formatError(RuntimeError("boom"), "print 1;", "<eval>") == "<eval>: Runtime Error: boom");
}
