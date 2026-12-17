

// kroma
#include <ReplController.hpp>

// catch2
#include <catch2/catch_test_macros.hpp>

// std
#include <sstream>

TEST_CASE("ReplController: input with open brackets is incomplete", "[ReplController]")
{
    ReplController controller;

    REQUIRE(controller.isComplete("print 1;"));
    REQUIRE(controller.isComplete(""));
    REQUIRE_FALSE(controller.isComplete("{"));
    REQUIRE_FALSE(controller.isComplete("if (true) {\n print 1;"));
    REQUIRE_FALSE(controller.isComplete("let a = [1,"));
    REQUIRE_FALSE(controller.isComplete("print (1 +"));
    REQUIRE(controller.isComplete("{ print 1; }"));
}

TEST_CASE("ReplController: lexical errors are not treated as incomplete input", "[ReplController]")
{
    ReplController controller;

    REQUIRE(controller.isComplete("print \"abc"));
}

TEST_CASE("ReplController: variables persist and may be redeclared", "[ReplController]")
{
    std::ostringstream out;
    std::ostringstream err;
    ReplController controller(out, err);

    controller.onCommand("let a = 1;");
    controller.onCommand("let a = a + 1;");
    controller.onCommand("print a;");

    REQUIRE(out.str() == "2\n");
    REQUIRE(err.str().empty());
}

TEST_CASE("ReplController: an error does not end the session", "[ReplController]")
{
    std::ostringstream out;
    std::ostringstream err;
    ReplController controller(out, err);

    controller.onCommand("print missing;");
    controller.onCommand("print 1 +;");
    controller.onCommand("print 5;");

    REQUIRE(out.str() == "5\n");
    REQUIRE(err.str().find("<repl>:1:7: Runtime Error: Undefined variable 'missing'.") == 0);
    REQUIRE(err.str().find("Syntax Error") != std::string::npos);
}

TEST_CASE("ReplController: multi-line blocks run once complete", "[ReplController]")
{
    std::ostringstream out;
    std::ostringstream err;
    ReplController controller(out, err);

    controller.onCommand("{\n  let x = 2;\n  print x * 3;\n}");

    REQUIRE(out.str() == "6\n");
    REQUIRE(err.str().empty());
}
