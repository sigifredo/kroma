

// own
#include <Value.hpp>

// kroma
#include <errors/ValueError.hpp>

// std
#include <cmath>
#include <cstdio>

namespace
{
    constexpr int MaxNesting = 100;
}

Value::Value() : data_(std::monostate{}) {}
Value::Value(const double &number) : data_(number) {}
Value::Value(const int &number) : data_(static_cast<double>(number)) {}
Value::Value(const std::int64_t &number) : data_(static_cast<double>(number)) {}
Value::Value(const std::string &str) : data_(str) {}
Value::Value(const char *cstr) : data_(std::string(cstr)) {}
Value::Value(const bool &boolean) : data_(boolean) {}
Value::Value(const std::vector<Value> &list) : data_(std::make_shared<std::vector<Value>>(list)) {}
Value::Value(std::vector<Value> &&list) : data_(std::make_shared<std::vector<Value>>(std::move(list))) {}
Value::Value(std::initializer_list<Value> list) : data_(std::make_shared<std::vector<Value>>(list)) {}

bool Value::asBool() const
{
    if (!isBool())
        throw ValueError("Value is not a boolean");

    return std::get<bool>(data_);
}

const std::vector<Value> &Value::asList() const
{
    if (!isList())
        throw ValueError("Value is not a list");

    return *std::get<ListPtr>(data_);
}

double Value::asNumber() const
{
    if (!isNumber())
        throw ValueError("Value is not a number");

    return std::get<double>(data_);
}

const std::string &Value::asString() const
{
    if (!isString())
        throw ValueError("Value is not a string");

    return std::get<std::string>(data_);
}

std::vector<Value> &Value::mutableList() const
{
    if (!isList())
        throw ValueError("Value is not a list");

    return *std::get<ListPtr>(data_);
}

bool Value::operator!=(const Value &other) const
{
    return !(*this == other);
}

bool Value::operator==(const Value &other) const
{
    return equals(other, 0);
}

std::string Value::toString() const
{
    return toString(0);
}

std::string Value::toString(const int &depth) const
{
    if (isNull())
        return "null";

    if (isBool())
        return asBool() ? "true" : "false";

    if (isNumber())
    {
        const double number = asNumber();

        if (number == 0.0)
            return "0";

        if (std::isnan(number))
            return "nan";

        if (std::isinf(number))
            return number < 0 ? "-inf" : "inf";

        char buffer[40];
        std::snprintf(buffer, sizeof(buffer), "%.15g", number);

        return buffer;
    }

    if (isString())
        return asString();

    if (depth > MaxNesting)
        return "[...]";

    std::string result;

    for (const auto &element : asList())
    {
        if (!result.empty())
            result += ", ";

        result += element.toString(depth + 1);
    }

    return "[" + result + "]";
}

const char *Value::typeName() const
{
    if (isNull())
        return "null";

    if (isBool())
        return "bool";

    if (isNumber())
        return "number";

    if (isString())
        return "string";

    return "list";
}

bool Value::equals(const Value &other, const int &depth) const
{
    if (data_.index() != other.data_.index())
        return false;

    if (isList())
    {
        const auto &a = std::get<ListPtr>(data_);
        const auto &b = std::get<ListPtr>(other.data_);

        if (a == b)
            return true;

        if (a->size() != b->size() || depth > MaxNesting)
            return false;

        for (size_t i = 0; i < a->size(); ++i)
        {
            if (!(*a)[i].equals((*b)[i], depth + 1))
                return false;
        }

        return true;
    }

    return data_ == other.data_;
}

std::ostream &operator<<(std::ostream &os, const Value &val)
{
    os << val.toString();
    return os;
}
