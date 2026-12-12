#include <simul/protocol/serialization/binarywriter.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>

using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;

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

enum class Color : std::uint8_t
{
    Red,
    Green,
    Blue,
    Count // keep last
};

} // namespace

TEST_CASE("fixed-width integers are little-endian")
{
    BinaryWriter writer{};
    writer.writeU8(0xab);
    writer.writeU16(0x1234);
    writer.writeU32(0x12345678);
    writer.writeU64(0x0102030405060708);

    // clang-format off
    const auto expected{bytes({
        0xab,                                           // u8
        0x34, 0x12,                                     // u16
        0x78, 0x56, 0x34, 0x12,                         // u32
        0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, // u64
    })};
    // clang-format on
    CHECK(writer.take() == expected);
}

TEST_CASE("a float is its IEEE 754 bits, little-endian")
{
    BinaryWriter writer{};
    writer.writeF32(1.0f);  // 0x3f800000
    writer.writeF32(-2.5f); // 0xc0200000

    CHECK(writer.take() == bytes({0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x20, 0xc0}));
}

TEST_CASE("a varuint uses 7 bits per byte, low bits first, in as few bytes as possible")
{
    const auto encode{[](std::uint64_t value) {
        BinaryWriter writer{};
        writer.writeVarUint(value);
        return writer.take();
    }};

    CHECK(encode(0) == bytes({0x00}));
    CHECK(encode(1) == bytes({0x01}));
    CHECK(encode(127) == bytes({0x7f}));
    CHECK(encode(128) == bytes({0x80, 0x01}));
    CHECK(encode(300) == bytes({0xac, 0x02}));
    CHECK(encode(16383) == bytes({0xff, 0x7f}));
    CHECK(encode(16384) == bytes({0x80, 0x80, 0x01}));
    CHECK(
        encode(std::numeric_limits<std::uint64_t>::max())
        == bytes({0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01}));
}

TEST_CASE("strings and byte blocks are prefixed with their length")
{
    BinaryWriter writer{};
    writer.writeString("h\xc3\xa9"); // "hé": 3 bytes, 2 characters
    writer.writeString("");
    writer.writeBytes(bytes({0x01, 0x02}));

    CHECK(writer.take() == bytes({0x03, 0x68, 0xc3, 0xa9, 0x00, 0x02, 0x01, 0x02}));
}

TEST_CASE("a length over 127 takes two bytes")
{
    BinaryWriter writer{};
    writer.writeString(std::string(200, 'x'));
    const auto written{writer.take()};

    REQUIRE(written.size() == 202);
    CHECK(written[0] == std::byte{0xc8});
    CHECK(written[1] == std::byte{0x01});
}

TEST_CASE("take empties the writer")
{
    BinaryWriter writer{};
    writer.writeU8(1);
    CHECK(writer.take().size() == 1);
    CHECK(writer.take().empty());

    writer.writeU8(2);
    CHECK(writer.take() == bytes({0x02}));
}

TEST_CASE("an enum is its value in one byte")
{
    BinaryWriter writer{};
    writer.writeEnum(Color::Red);
    writer.writeEnum(Color::Blue);
    CHECK(writer.take() == bytes({0x00, 0x02}));
}
