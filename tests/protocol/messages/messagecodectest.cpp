#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/message.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstddef>
#include <limits>
#include <string>
#include <variant>

using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::Disconnect;
using simul::protocol::DisconnectReason;
using simul::protocol::ErrorCode;
using simul::protocol::Hello;
using simul::protocol::Message;
using simul::protocol::MessageCodec;
using simul::protocol::MessageType;
using simul::protocol::Ping;
using simul::protocol::Pong;
using simul::protocol::PROTOCOL_VERSION;
using simul::protocol::RequestFailed;
using simul::protocol::Welcome;

namespace
{

// One per alternative of Message, with no field at its default value, so the round trip catches a
// field that encode() or decode() leaves out. A message without one doesn't compile.
template <typename T>
T sample()
{
    static_assert(sizeof(T) == 0, "add a sample<T>() specialisation for the new message");
    return T{};
}

template <>
Hello sample<Hello>()
{
    return Hello{PROTOCOL_VERSION, "simul-tests \xc5\xbe"};
}

template <>
Welcome sample<Welcome>()
{
    return Welcome{PROTOCOL_VERSION, 65536, 5000, "0.2.0 (3da6716)"};
}

template <>
Ping sample<Ping>()
{
    return Ping{0xdeadbeef, std::numeric_limits<std::uint64_t>::max()};
}

template <>
Pong sample<Pong>()
{
    return Pong{0xdeadbeef, 0x0102030405060708};
}

template <>
Disconnect sample<Disconnect>()
{
    return Disconnect{DisconnectReason::UnsupportedVersion};
}

template <>
RequestFailed sample<RequestFailed>()
{
    return RequestFailed{42, ErrorCode::InvalidRequest, "not in a lobby"};
}

} // namespace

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
