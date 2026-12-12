#include <simul/protocol/messages/handshake.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <string>

using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::Hello;
using simul::protocol::MessageCodec;
using simul::protocol::MessageType;
using simul::protocol::Welcome;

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

} // namespace

TEST_CASE("Hello is the protocol version, then the client name")
{
    // clang-format off
    const auto expected{bytes({
        0x02, 0x01,     // protocol version
        0x02, 'a', 'b', // client name
    })};
    // clang-format on
    CHECK(encoded(Hello{0x0102, "ab"}) == expected);
}

TEST_CASE("Welcome is the protocol version, frame size, heartbeat interval, then server version")
{
    // clang-format off
    const auto expected{bytes({
        0x01, 0x00,             // protocol version
        0x00, 0x00, 0x01, 0x00, // max frame size
        0x88, 0x13, 0x00, 0x00, // heartbeat interval
        0x03, '0', '.', '2',    // server version
    })};
    // clang-format on
    CHECK(encoded(Welcome{1, 0x00010000, 5000, "0.2"}) == expected);
}

TEST_CASE("handshake messages return what they were constructed with")
{
    const Hello hello{3, "simul-bot"};
    CHECK(hello.protocolVersion() == 3);
    CHECK(hello.clientName() == "simul-bot");

    const Welcome welcome{1, 65536, 5000, "0.2.0 (abc)"};
    CHECK(welcome.protocolVersion() == 1);
    CHECK(welcome.maxFrameSize() == 65536);
    CHECK(welcome.heartbeatIntervalMs() == 5000);
    CHECK(welcome.serverVersion() == "0.2.0 (abc)");
}

TEST_CASE("handshake strings over the limit are rejected at construction")
{
    const std::string longestName(Hello::MAX_CLIENT_NAME_LENGTH, 'x');
    CHECK_NOTHROW(Hello{1, longestName});
    CHECK_THROWS_AS((Hello{1, longestName + "x"}), std::invalid_argument);

    const std::string longestVersion(Welcome::MAX_SERVER_VERSION_LENGTH, 'x');
    CHECK_NOTHROW(Welcome{1, 2, 3, longestVersion});
    CHECK_THROWS_AS((Welcome{1, 2, 3, longestVersion + "x"}), std::invalid_argument);
}

TEST_CASE("a received client name over the limit fails")
{
    BinaryWriter writer{};
    writer.writeU16(1);
    writer.writeString(std::string(Hello::MAX_CLIENT_NAME_LENGTH + 1, 'x'));
    const auto body{writer.take()};
    CHECK_THROWS_AS(MessageCodec::decode(MessageType::Hello, body), DecodeError);
}
