

// kroma
#include <Value.hpp>

// catch2
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Value supports empty construction", "[Value]")
{
    Value v;
    REQUIRE(v.isNull());
}

TEST_CASE("Value supports construction from int", "[Value]")
{
    Value v(41);
    REQUIRE(v.isNumber());
    REQUIRE(v.asNumber() == Catch::Approx(41.0));
}

TEST_CASE("Value supports construction from int64_t", "[Value]")
{
    std::int64_t number = 35;
    Value v(number);

    REQUIRE(v.isNumber());
    REQUIRE(v.asNumber() == Catch::Approx(35.0));
}

TEST_CASE("Value supports construction from double", "[Value]")
{
    Value v(3.1415);

    REQUIRE(v.isNumber());
    REQUIRE(v.asNumber() == Catch::Approx(3.1415));
}

TEST_CASE("Value supports construction from std::string", "[Value]")
{
    Value v(std::string("hello"));

    REQUIRE(v.isString());
    REQUIRE(v.asString() == "hello");
}

TEST_CASE("Value supports construction from const char*", "[Value]")
{
    Value v("world");

    REQUIRE(v.isString());
    REQUIRE(v.asString() == "world");
}

TEST_CASE("Value supports construction from bool", "[Value]")
{
    Value v(true);

    REQUIRE(v.isBool());
    REQUIRE(v.asBool());
}

TEST_CASE("Value supports equality operator", "[Value]")
{
    Value v1(42);
    Value v2(42.0);
    REQUIRE(v1 == v2);
    REQUIRE(v1 == 42);

    Value s1("hello");
    Value s2(std::string("hello"));
    REQUIRE(s1.asString() == "hello");
    REQUIRE(s1 == s2);

    Value b1(true);
    Value b2(true);
    REQUIRE(b1.asBool() == true);
    REQUIRE(b1 == b2);

    Value a1({1, 2, 3});
    Value a2({1, 2, 3});
    REQUIRE(a1 == a2);
}

TEST_CASE("Value supports inequality operator", "[Value]")
{
    Value v1(42);
    Value v2(42.1);
    REQUIRE(v1 != v2);
    REQUIRE(v1 != 41);

    Value s1("hello");
    Value s2(std::string("hello "));
    REQUIRE(s1.asString() != "hello!");
    REQUIRE(s1 != s2);

    Value b1(true);
    Value b2(false);
    REQUIRE(b1.asBool() != false);
    REQUIRE(b1 != b2);

    Value a1({1, 2, 3});
    Value a2({1, 3});
    REQUIRE(a1 != a2);
}

TEST_CASE("Value supports toString()", "[Value]")
{
    Value v1(42);
    REQUIRE(v1.toString() == "42");

    Value v2(3.14);
    REQUIRE(v2.toString() == "3.14");

    Value v3("test");
    REQUIRE(v3.toString() == "test");

    Value v4(true);
    REQUIRE(v4.toString() == "true");

    Value v5(false);
    REQUIRE(v5.toString() == "false");

    Value v6;
    REQUIRE(v6.toString() == "null");

    Value v7({1, 2});
    REQUIRE(v7.toString() == "[1, 2]");
}

TEST_CASE("Value: truthiness", "[Value]")
{
    REQUIRE_FALSE(Value().isTruthy());
    REQUIRE_FALSE(Value(false).isTruthy());
    REQUIRE(Value(true).isTruthy());
    REQUIRE(Value(0).isTruthy());
    REQUIRE(Value("").isTruthy());
    REQUIRE(Value({}).isTruthy());
}

TEST_CASE("Value: booleans and numbers are different types", "[Value]")
{
    REQUIRE(Value(true).isBool());
    REQUIRE_FALSE(Value(true).isNumber());
    REQUIRE(Value(true) != Value(1));
    REQUIRE(Value(false) != Value());
}

TEST_CASE("Value: lists have reference semantics", "[Value]")
{
    Value a({Value(1), Value(2)});
    Value b = a;

    b.mutableList()[0] = Value(9);

    REQUIRE(a.asList()[0] == Value(9));
    REQUIRE(a == b);
}

TEST_CASE("Value: list equality compares contents", "[Value]")
{
    REQUIRE(Value({Value(1), Value({Value(2)})}) == Value({Value(1), Value({Value(2)})}));
    REQUIRE(Value({Value(1)}) != Value({Value(2)}));
    REQUIRE(Value({Value(1)}) != Value({Value(1), Value(1)}));
}

TEST_CASE("Value: number formatting", "[Value]")
{
    REQUIRE(Value(0.1 + 0.2).toString() == "0.3");
    REQUIRE(Value(-0.0).toString() == "0");
    REQUIRE(Value(1e-7).toString() == "1e-07");
    REQUIRE(Value(1.5).toString() == "1.5");
    REQUIRE(Value(1e21).toString() == "1e+21");
    REQUIRE(Value(-12.0).toString() == "-12");
}

TEST_CASE("Value: type names", "[Value]")
{
    REQUIRE(std::string(Value().typeName()) == "null");
    REQUIRE(std::string(Value(true).typeName()) == "bool");
    REQUIRE(std::string(Value(1).typeName()) == "number");
    REQUIRE(std::string(Value("a").typeName()) == "string");
    REQUIRE(std::string(Value({}).typeName()) == "list");
}
