#include <simul/protocol/messages/boundedstring.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <stdexcept>
#include <string>

using simul::protocol::BoundedString;

TEST_CASE("a BoundedString accepts strings up to its limit")
{
    CHECK(BoundedString<3>{}.value().empty());
    CHECK(BoundedString<3>{"abc"}.value() == "abc");
    // The limit counts bytes: "ž" is two.
    CHECK(BoundedString<4>{"ab\xc5\xbe"}.value() == "ab\xc5\xbe");
}

TEST_CASE("a BoundedString over its limit is rejected")
{
    CHECK_THROWS_AS(BoundedString<3>{"abcd"}, std::invalid_argument);
    CHECK_THROWS_AS(BoundedString<3>{"a\xc5\xbe\xc5\xbe"}, std::invalid_argument);
    CHECK_THROWS_WITH(
        BoundedString<0>{"a"},
        Catch::Matchers::ContainsSubstring("string of 1 bytes is over the limit 0"));
}

TEST_CASE("BoundedStrings compare by value")
{
    CHECK(BoundedString<8>{"same"} == BoundedString<8>{"same"});
    CHECK(BoundedString<8>{"same"} != BoundedString<8>{"other"});
    CHECK(BoundedString<8>{} == BoundedString<8>{""});
}
