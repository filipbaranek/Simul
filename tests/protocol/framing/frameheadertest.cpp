#include <simul/protocol/framing/frameheader.hpp>
#include <simul/protocol/framing/protocolerror.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstddef>
#include <initializer_list>

using simul::protocol::BinaryReader;
using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::FrameHeader;
using simul::protocol::MessageType;
using simul::protocol::ProtocolError;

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

FrameHeader decoded(const Bytes& input)
{
    BinaryReader reader{input};
    return FrameHeader::decode(reader);
}

} // namespace

TEST_CASE("a frame header is the payload size, type, flags and a reserved byte")
{
    BinaryWriter writer{};
    FrameHeader{0x00010203, MessageType::Welcome}.encode(writer);
    // clang-format off
    const auto expected{bytes({
        0x03, 0x02, 0x01, 0x00, // payload size
        0x01, 0x01,             // type 0x0101
        0x00,                   // flags
        0x00,                   // reserved
    })};
    // clang-format on
    CHECK(writer.take() == expected);
    CHECK(expected.size() == FrameHeader::SIZE);
}

TEST_CASE("a frame header survives encode and decode")
{
    const FrameHeader header{65536, MessageType::Ping};
    BinaryWriter      writer{};
    header.encode(writer);
    const auto decodedHeader{decoded(writer.take())};
    CHECK(decodedHeader == header);
    CHECK(decodedHeader.payloadSize() == 65536);
    CHECK(decodedHeader.type() == MessageType::Ping);
}

TEST_CASE("a frame header accepts any type value")
{
    // Unknown types are MessageCodec's to reject, with a DecodeError.
    CHECK(
        decoded(bytes({0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00})).type()
        == static_cast<MessageType>(0xffff));
}

TEST_CASE("a frame header with flags or a reserved byte set fails")
{
    const auto withFlags{bytes({0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00})};
    const auto withReserved{bytes({0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x80})};
    CHECK_THROWS_AS(decoded(withFlags), ProtocolError);
    CHECK_THROWS_WITH(decoded(withFlags), Catch::Matchers::ContainsSubstring("flags 1"));
    CHECK_THROWS_AS(decoded(withReserved), ProtocolError);
    CHECK_THROWS_WITH(
        decoded(withReserved),
        Catch::Matchers::ContainsSubstring("reserved byte 128"));
}

TEST_CASE("a frame header cut short fails")
{
    CHECK_THROWS_AS(decoded(bytes({0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00})), DecodeError);
}
