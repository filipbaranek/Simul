#include <simul/protocol/messages/connection.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <variant>

using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::Disconnect;
using simul::protocol::DisconnectReason;
using simul::protocol::ErrorCode;
using simul::protocol::Message;
using simul::protocol::MessageCodec;
using simul::protocol::MessageType;
using simul::protocol::Ping;
using simul::protocol::Pong;
using simul::protocol::RequestFailed;

namespace
{

Bytes bytes(std::initializer_list<int> values)
{
    Bytes result{};
    for (const int value : values) {
        result.push_back(static_cast<std::byte>(value));
    }
    return result;
}

template <typename T>
Bytes encoded(const T& message)
{
    BinaryWriter writer{};
    message.encode(writer);
    return writer.take();
}

template <typename T>
T roundTripped(const T& message)
{
    const auto    body{MessageCodec::encode(Message{message})};
    const Message decoded{MessageCodec::decode(T::TYPE, body)};
    return std::get<T>(decoded);
}

} // namespace

TEST_CASE("Ping and Pong are the nonce, then the time")
{
    // clang-format off
    const auto expected{bytes({
        0x04, 0x03, 0x02, 0x01,                         // nonce
        0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // time
    })};
    // clang-format on
    CHECK(encoded(Ping{0x01020304, 5}) == expected);
    CHECK(encoded(Pong{0x01020304, 5}) == expected);
}

TEST_CASE("Disconnect is its reason in one byte")
{
    CHECK(encoded(Disconnect{DisconnectReason::ClientQuit}) == bytes({0x00}));
    CHECK(encoded(Disconnect{DisconnectReason::UnsupportedVersion}) == bytes({0x04}));
}

TEST_CASE("RequestFailed is the request id, code, then message")
{
    // clang-format off
    const auto expected{bytes({
        0x07, 0x00, 0x00, 0x00, // request id
        0x01,                   // code
        0x02, 'n', 'o',         // message
    })};
    // clang-format on
    CHECK(encoded(RequestFailed{7, ErrorCode::InvalidRequest, "no"}) == expected);
}

TEST_CASE("connection messages return what they were constructed with")
{
    const Ping ping{1, 2};
    CHECK(ping.nonce() == 1);
    CHECK(ping.sentAtUs() == 2);

    const Pong pong{3, 4};
    CHECK(pong.nonce() == 3);
    CHECK(pong.echoSentAtUs() == 4);

    CHECK(Disconnect{DisconnectReason::Kicked}.reason() == DisconnectReason::Kicked);

    const RequestFailed failed{5, ErrorCode::Internal, "oops"};
    CHECK(failed.requestId() == 5);
    CHECK(failed.code() == ErrorCode::Internal);
    CHECK(failed.message() == "oops");
}

TEST_CASE("every DisconnectReason and ErrorCode survives the codec")
{
    for (std::uint8_t i{}; i < static_cast<std::uint8_t>(DisconnectReason::Count); ++i) {
        CAPTURE(i);
        const Disconnect message{static_cast<DisconnectReason>(i)};
        CHECK(roundTripped(message) == message);
    }
    for (std::uint8_t i{}; i < static_cast<std::uint8_t>(ErrorCode::Count); ++i) {
        CAPTURE(i);
        const RequestFailed message{1, static_cast<ErrorCode>(i), ""};
        CHECK(roundTripped(message) == message);
    }
}

TEST_CASE("unknown reasons and codes fail")
{
    const auto reason{bytes({static_cast<int>(DisconnectReason::Count)})};
    CHECK_THROWS_AS(MessageCodec::decode(MessageType::Disconnect, reason), DecodeError);

    const auto failed{bytes({0x01, 0x00, 0x00, 0x00, static_cast<int>(ErrorCode::Count), 0x00})};
    CHECK_THROWS_AS(MessageCodec::decode(MessageType::RequestFailed, failed), DecodeError);
}

TEST_CASE("a RequestFailed message over the limit is rejected at construction")
{
    const std::string longest(RequestFailed::MAX_MESSAGE_LENGTH, 'x');
    CHECK_NOTHROW(RequestFailed{1, ErrorCode::Internal, longest});
    CHECK_THROWS_AS((RequestFailed{1, ErrorCode::Internal, longest + "x"}), std::invalid_argument);
}
