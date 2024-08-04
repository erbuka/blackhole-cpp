#pragma once

#include <unordered_map>
#include <variant>
#include <string>
#include <stdexcept>
#include <concepts>

namespace json {

  class json_null {
  public:
    json_null() = default;
    json_null(std::nullptr_t) {}
    bool operator==(const json_null&) const { return true; }
    bool operator!=(const json_null&) const { return false; }
  };

  class json_string {
  public:
    json_string(const std::string_view value) : _value(value) {}

    template<std::size_t N>
    json_string(const char(&value)[N]) : _value(value) {}

    auto operator<=>(const json_string& other) const { return _value <=> other._value; };
    bool operator==(const json_string& other) const = default;
    bool operator!=(const json_string& other) const = default;

    std::string value() const { return _value; }
  private:
    std::string _value{};
  };

  class json_number {
  public:
    json_number(double value) : _value(value) {}
    auto operator<=>(const json_number& other) const { return _value <=> other._value; };
    bool operator==(const json_number& other) const = default;
    bool operator!=(const json_number& other) const = default;
    double value() const { return _value; }
  private:
    double _value{};
  };

  class json_value;

  using json_array = std::vector<json_value>;
  using json_object = std::unordered_map<std::string, json_value>;

  using json_value_variant = std::variant<
    json_array,
    json_object,
    json_null,
    json_string,
    json_number>;

  class json_value : public json_value_variant {
  public:

    using json_value_variant::json_value_variant;
    using json_value_variant::operator=;
    std::string dump() const;
  };

  constexpr bool operator==(const json_value& lhs, const json_value& rhs) {
    return static_cast<json_value_variant>(lhs) == static_cast<json_value_variant>(rhs);
  } 

  constexpr bool operator!=(const json_value& lhs, const json_value& rhs) {
    return static_cast<json_value_variant>(lhs) != static_cast<json_value_variant>(rhs);
  }


}