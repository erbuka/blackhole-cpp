#include <json/json.hpp>  

#include "macros.hpp"

int main() {
  using namespace json;

  json_string str{ "Hello, World!" };
  json_number num{ 123.123 };

  ASSERT_TRUE(str.value() == "Hello, World!");
  ASSERT_TRUE(num.value() == 123.123);
  ASSERT_TRUE(str == str);
  ASSERT_TRUE(num == num);
  ASSERT_TRUE(json_value{ str } != json_value{ num });

  json_object obj = {
    { "key1", str },
    { "key2", num },
    { "keyArr", json_array{1,2,3} },
    { "keyObj", json_object{{"key1", str}, {"key2", num}} }
  };

  obj["key1"] = str;
  obj["key2"] = num;
  obj["key3"] = "Test";
  obj["key3"] = 4.0f;
  obj["key3"] = nullptr;

  json_value val0{ 1.0f };
  json_value val1{ "Hello, World!" };
  json_value val2{ nullptr };

  ASSERT_TRUE(val0 == 1.0f);
  ASSERT_TRUE(val1 == "Hello, World!");
  ASSERT_TRUE(val2 == nullptr);

  json_array arr = { 1.0f, "Hello, World!", nullptr };

  arr.push_back(str);
  arr.push_back(num);

  return 0;
}