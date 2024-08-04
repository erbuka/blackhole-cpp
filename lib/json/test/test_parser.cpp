#include <string_view>
#include <sstream>
#include <iostream>

#include "macros.hpp"

#include "parser.hpp"
#include "lexer.hpp"


bool parse_test(const std::string_view src, const json::json_value comp) {
  std::stringstream ss(std::string{ src });
  json::internal::lexer lex(ss);
  json::internal::parser par(lex);
  json::json_value parsed = par.parse();

  std::cout << parsed.dump() << std::endl;

  return parsed == comp;
}

int main() {

  try {
    ASSERT_TRUE(parse_test("1", json::json_number(1)));
    ASSERT_TRUE(parse_test("\"Hello, World!\"", json::json_string("Hello, World!")));
    ASSERT_TRUE(parse_test("null", json::json_null{}));
    ASSERT_FALSE(parse_test("1", json::json_string("1")));
    ASSERT_FALSE(parse_test("\"null\"", json::json_null{}));

    ASSERT_TRUE(parse_test("[]", json::json_array{}));
    ASSERT_TRUE(parse_test("[1, null, \"Hello\"]", json::json_array{ 1, nullptr, "Hello" }));
    ASSERT_FALSE(parse_test("[1, null, \"Hello\"]", json::json_array{ "1", nullptr, "Hello" }));

    ASSERT_TRUE(parse_test("{}", json::json_object()));
    ASSERT_TRUE(parse_test("{\"a\":1}", json::json_object({ {"a", 1} })));
    ASSERT_TRUE(parse_test("{\"a\":1, \"b\":null}", json::json_object({ {"a", 1}, {"b", nullptr} })));
    ASSERT_TRUE(parse_test("[{\"a\":1, \"b\":null}]", json::json_array({ json::json_object({ {"a", 1}, {"b", nullptr} }) })));

    {
      ASSERT_TRUE(parse_test("[{}]", json::json_array({ json::json_object{} })));
      ASSERT_TRUE(parse_test("[[]]", json::json_array{{ json::json_array{} }} ));
      ASSERT_TRUE(parse_test("[[1, 2, 3]]", json::json_array{{ json::json_array{1, 2, 3} }} ));
    }
    return 0;

  }
  catch (std::runtime_error& err) {
    std::cout << err.what() << '\n';
    return 1;
  }
}