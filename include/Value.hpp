

#ifndef VALUE_HPP
#define VALUE_HPP

// std
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

/**
 * @class Value
 * @brief A Kroma runtime value: null, number, string, boolean or list.
 *
 * Lists have reference semantics: copying a `Value` that holds a list shares the same
 * underlying storage, so `let b = a; b[0] = 1;` also changes `a`.
 */
class Value
{
public:
    using ListPtr = std::shared_ptr<std::vector<Value>>;
    using VariantType = std::variant<std::monostate, double, std::string, bool, ListPtr>;

    Value();
    Value(const Value &other) = default;
    Value(const int &number);
    Value(const std::int64_t &number);
    Value(const double &number);
    explicit Value(const std::string &str);
    explicit Value(const char *cstr);
    explicit Value(const bool &boolean);
    explicit Value(const std::vector<Value> &list);
    explicit Value(std::vector<Value> &&list);
    explicit Value(std::initializer_list<Value> list);

    bool asBool() const;
    const std::vector<Value> &asList() const;
    double asNumber() const;
    const std::string &asString() const;

    bool isBool() const;
    bool isList() const;
    bool isNull() const;
    bool isNumber() const;
    bool isString() const;

    /// True unless the value is `null` or `false`.
    bool isTruthy() const;

    /// Mutable access to the elements of a list (shared by every copy of this value).
    std::vector<Value> &mutableList() const;

    std::string toString() const;

    /// Name of the value's type: `null`, `number`, `string`, `bool` or `list`.
    const char *typeName() const;

    friend std::ostream &operator<<(std::ostream &os, const Value &val);
    bool operator!=(const Value &other) const;
    Value &operator=(const Value &other) = default;
    bool operator==(const Value &other) const;

    template <typename Visitor>
    static Value visit(Visitor &&visitor, const Value &left, const Value &right);

private:
    VariantType data_;

    bool equals(const Value &other, const int &depth) const;
    std::string toString(const int &depth) const;
};

inline bool Value::isBool() const { return std::holds_alternative<bool>(data_); }
inline bool Value::isList() const { return std::holds_alternative<ListPtr>(data_); }
inline bool Value::isNull() const { return std::holds_alternative<std::monostate>(data_); }
inline bool Value::isNumber() const { return std::holds_alternative<double>(data_); }
inline bool Value::isString() const { return std::holds_alternative<std::string>(data_); }
inline bool Value::isTruthy() const { return !isNull() && !(isBool() && !asBool()); }

template <typename Visitor>
inline Value Value::visit(Visitor &&visitor, const Value &left, const Value &right)
{
    return std::visit(std::forward<Visitor>(visitor), left.data_, right.data_);
}

#endif
