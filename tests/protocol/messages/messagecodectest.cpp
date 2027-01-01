#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/message.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include "protocol/messages/samples.hpp"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstddef>
#include <string>
#include <variant>

using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::Message;
using simul::protocol::MessageCodec;
using simul::protocol::MessageType;

using simul::protocol::test::sample;

TEMPLATE_LIST_TEST_CASE("every message survives the codec", "", Message)
{
    REQUIRE(sample<TestType>() != TestType{});

    for (const TestType& original : {TestType{}, sample<TestType>()}) {
        const Bytes   body{MessageCodec::encode(Message{original})};
        const Message decoded{MessageCodec::decode(TestType::TYPE, body)};
        REQUIRE(std::holds_alternative<TestType>(decoded));
        CHECK(std::get<TestType>(decoded) == original);
    }
}

TEMPLATE_LIST_TEST_CASE("messageType names the message a Message holds", "", Message)
{
    CHECK(messageType(Message{sample<TestType>()}) == TestType::TYPE);
}

TEMPLATE_LIST_TEST_CASE("a body cut short fails", "", Message)
{
    const Bytes full{MessageCodec::encode(Message{sample<TestType>()})};
    for (std::size_t length{}; length < full.size(); ++length) {
        CAPTURE(length);
        // A copy of exactly that size, so ASan reports any read past it.
        const Bytes cut{full.begin(), full.begin() + static_cast<std::ptrdiff_t>(length)};
        CHECK_THROWS_AS(MessageCodec::decode(TestType::TYPE, cut), DecodeError);
    }
}

TEMPLATE_LIST_TEST_CASE("bytes after the body fail", "", Message)
{
    Bytes body{MessageCodec::encode(Message{sample<TestType>()})};
    body.push_back(std::byte{0x00});
    CHECK_THROWS_WITH(
        MessageCodec::decode(TestType::TYPE, body),
        Catch::Matchers::ContainsSubstring("trailing bytes after the body (1)"));
}

TEST_CASE("unknown message types fail")
{
    for (const int raw : {0x0000, 0x0005, 0x00ff, 0x0102, 0xffff}) {
        CAPTURE(raw);
        CHECK_THROWS_WITH(
            MessageCodec::decode(static_cast<MessageType>(raw), {}),
            Catch::Matchers::ContainsSubstring("unknown message type " + std::to_string(raw)));
    }
}
