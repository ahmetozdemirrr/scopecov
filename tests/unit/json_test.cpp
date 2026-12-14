#include "support/json.hpp"

#include <doctest/doctest.h>

using namespace scopecov;

TEST_CASE("json: reads nested values") {
    const json::Value doc =
        json::parse(R"( {"a": [1, true, null, "x"], "b": {"c": 18446744073709551615}} )");
    const json::Array &a = json::as_array(json::at(doc, "a"));
    REQUIRE(a.size() == 4);
    CHECK(json::as_uint(a[0]) == 1);
    CHECK(json::as_bool(a[1]));
    CHECK(std::holds_alternative<std::nullptr_t>(a[2].data));
    CHECK(json::as_string(a[3]) == "x");
    CHECK(json::as_uint(json::at(json::at(doc, "b"), "c")) == 18446744073709551615u);
    CHECK(json::find(doc, "missing") == nullptr);
}

TEST_CASE("json: decodes string escapes to UTF-8") {
    const json::Value doc = json::parse(R"("C:\\src\/a\u00e7\ud83d\ude00\n")");
    CHECK(json::as_string(doc) == "C:\\src/a\xC3\xA7\xF0\x9F\x98\x80\n");
}

TEST_CASE("json: rejects malformed input") {
    CHECK_THROWS_AS(json::parse("{\"a\": 1,}"), json::Error);
    CHECK_THROWS_AS(json::parse("[1] 2"), json::Error);
    CHECK_THROWS_AS(json::parse("\"open"), json::Error);
    CHECK_THROWS_AS(json::parse("tru"), json::Error);
    CHECK_THROWS_AS(json::as_uint(json::parse("-1")), json::Error);
    CHECK_THROWS_AS(json::at(json::parse("{}"), "x"), json::Error);
}
