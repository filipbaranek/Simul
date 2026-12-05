#include <simul/protocol/identifiers/lobbycode.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>

using simul::protocol::LobbyCode;

TEST_CASE("the alphabet has 32 distinct characters without ambiguous ones")
{
    const std::set<char> distinct{LobbyCode::ALPHABET.begin(), LobbyCode::ALPHABET.end()};
    CHECK(LobbyCode::ALPHABET.size() == 32);
    CHECK(distinct.size() == LobbyCode::ALPHABET.size());
    for (const char ambiguous : std::string_view{"0O1I"}) {
        CHECK(LobbyCode::ALPHABET.find(ambiguous) == std::string_view::npos);
    }
}

TEST_CASE("a valid code round-trips through parse and toString")
{
    const auto code{LobbyCode::parse("K7MX2Q")};
    REQUIRE(code);
    CHECK(code->toString() == "K7MX2Q");
}

TEST_CASE("every alphabet character is accepted in every position")
{
    for (std::size_t position{}; position < LobbyCode::LENGTH; ++position) {
        for (const char c : LobbyCode::ALPHABET) {
            std::string text(LobbyCode::LENGTH, 'A');
            text[position] = c;
            CAPTURE(text);
            const auto code{LobbyCode::parse(text)};
            REQUIRE(code);
            CHECK(code->toString() == text);
        }
    }
}

TEST_CASE("codes of the wrong length are rejected")
{
    CHECK_FALSE(LobbyCode::parse(""));
    CHECK_FALSE(LobbyCode::parse("K7MX2"));
    CHECK_FALSE(LobbyCode::parse("K7MX2QA"));
}

TEST_CASE("codes with characters outside the alphabet are rejected")
{
    CHECK_FALSE(LobbyCode::parse("K7MX20")); // zero
    CHECK_FALSE(LobbyCode::parse("K7MX2O")); // letter O
    CHECK_FALSE(LobbyCode::parse("K7MX21")); // one
    CHECK_FALSE(LobbyCode::parse("K7MX2I")); // letter I
    CHECK_FALSE(LobbyCode::parse("k7mx2q"));
    CHECK_FALSE(LobbyCode::parse("K7MX2q"));
    CHECK_FALSE(LobbyCode::parse("K7M-2Q"));
    CHECK_FALSE(LobbyCode::parse("K7M 2Q"));
    CHECK_FALSE(LobbyCode::parse(std::string_view{"K7M\0" "2Q", 6}));
}

TEST_CASE("a default code is valid")
{
    const LobbyCode code{};
    CHECK(code.toString() == "222222");
    CHECK(LobbyCode::parse(code.toString()) == code);
}

TEST_CASE("LobbyCode works as an unordered_map key")
{
    const auto first{LobbyCode::parse("AAAAAA").value()};
    const auto second{LobbyCode::parse("AAAAAB").value()};

    std::unordered_map<LobbyCode, int> lobbies{};
    lobbies[first] = 1;
    lobbies[second] = 2;

    CHECK(first != second);
    REQUIRE(lobbies.size() == 2);
    CHECK(lobbies.at(first) == 1);
    CHECK(lobbies.at(*LobbyCode::parse("AAAAAB")) == 2);
}
