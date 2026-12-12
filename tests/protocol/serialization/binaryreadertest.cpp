#include <simul/protocol/serialization/binaryreader.hpp>
#include <simul/protocol/serialization/binarywriter.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <span>
#include <string>
#include <string_view>

using simul::protocol::BinaryReader;
using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::WireEnum;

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
using Max = std::numeric_limits<T>;

enum class Color : std::uint8_t
{
    Red,
    Green,
    Blue,
    Count // keep last
};

enum class NoCount : std::uint8_t
{
    A,
    B
};

enum class TooWide : std::uint16_t
{
    A,
    Count // keep last
};

static_assert(WireEnum<Color>);
static_assert(!WireEnum<NoCount>);
static_assert(!WireEnum<TooWide>);

// Writes one value of every kind, so tests can cut the result anywhere.
Bytes everyKind()
{
    BinaryWriter writer{};
    writer.writeU8(0xab);
    writer.writeU16(0x1234);
    writer.writeU32(0x12345678);
    writer.writeU64(0x0102030405060708);
    writer.writeF32(1.5f);
    writer.writeVarUint(300);
    writer.writeString("h\xc3\xa9");
    writer.writeBytes(bytes({0x01, 0x02, 0x03}));
    return writer.take();
}

void readEveryKind(BinaryReader& reader)
{
    CHECK(reader.readU8() == 0xab);
    CHECK(reader.readU16() == 0x1234);
    CHECK(reader.readU32() == 0x12345678);
    CHECK(reader.readU64() == 0x0102030405060708);
    CHECK(reader.readF32() == 1.5f);
    CHECK(reader.readVarUint() == 300);
    CHECK(reader.readString(10) == "h\xc3\xa9");
    CHECK(reader.readBytes(10) == bytes({0x01, 0x02, 0x03}));
}

// Reads what everyKind() wrote without checking it, so a DecodeError reaches the caller.
void skipEveryKind(BinaryReader& reader)
{
    reader.readU8();
    reader.readU16();
    reader.readU32();
    reader.readU64();
    reader.readF32();
    reader.readVarUint();
    reader.readString(10);
    reader.readBytes(10);
}

std::uint64_t decodeVarUint(const Bytes& input)
{
    BinaryReader reader{input};
    return reader.readVarUint();
}

std::string decodeString(std::string_view raw)
{
    BinaryWriter writer{};
    writer.writeBytes(std::as_bytes(std::span{raw}));
    const auto   input{writer.take()};
    BinaryReader reader{input};
    return reader.readString(100);
}

} // namespace

TEST_CASE("every kind of value round-trips")
{
    const auto   input{everyKind()};
    BinaryReader reader{input};
    readEveryKind(reader);
    CHECK(reader.remaining() == 0);
}

TEST_CASE("integers round-trip at their limits")
{
    BinaryWriter writer{};
    writer.writeU8(0);
    writer.writeU8(Max<std::uint8_t>::max());
    writer.writeU16(0);
    writer.writeU16(Max<std::uint16_t>::max());
    writer.writeU32(0);
    writer.writeU32(Max<std::uint32_t>::max());
    writer.writeU64(0);
    writer.writeU64(Max<std::uint64_t>::max());
    const auto input{writer.take()};

    BinaryReader reader{input};
    CHECK(reader.readU8() == 0);
    CHECK(reader.readU8() == Max<std::uint8_t>::max());
    CHECK(reader.readU16() == 0);
    CHECK(reader.readU16() == Max<std::uint16_t>::max());
    CHECK(reader.readU32() == 0);
    CHECK(reader.readU32() == Max<std::uint32_t>::max());
    CHECK(reader.readU64() == 0);
    CHECK(reader.readU64() == Max<std::uint64_t>::max());
    CHECK(reader.remaining() == 0);
}

TEST_CASE("float bit patterns survive unchanged")
{
    // Compared as bits: NaN != NaN, and -0.0 == 0.0.
    const std::uint32_t patterns[]{
        0x00000000, // 0.0
        0x80000000, // -0.0
        0x7f800000, // inf
        0xff800000, // -inf
        0x7fc00000, // quiet NaN
        0x7fc00001, // quiet NaN with a payload
        0x7f800001, // signalling NaN
        0x00000001, // smallest denormal
        0x7f7fffff, // largest finite
    };
    for (const std::uint32_t bits : patterns) {
        CAPTURE(bits);
        BinaryWriter writer{};
        writer.writeF32(std::bit_cast<float>(bits));
        const auto   input{writer.take()};
        BinaryReader reader{input};
        CHECK(std::bit_cast<std::uint32_t>(reader.readF32()) == bits);
    }
}

TEST_CASE("varuints round-trip around every byte boundary")
{
    // 2^(7k) - 1 is the largest value in k bytes, 2^(7k) the smallest in k + 1.
    for (unsigned k{1}; k <= 9; ++k) {
        const std::uint64_t smallestInNextLength{std::uint64_t{1} << (7 * k)};
        for (const std::uint64_t value : {smallestInNextLength - 1, smallestInNextLength}) {
            CAPTURE(value);
            BinaryWriter writer{};
            writer.writeVarUint(value);
            CHECK(decodeVarUint(writer.take()) == value);
        }
    }
    for (const std::uint64_t value : {std::uint64_t{0}, Max<std::uint64_t>::max()}) {
        BinaryWriter writer{};
        writer.writeVarUint(value);
        CHECK(decodeVarUint(writer.take()) == value);
    }
}

TEST_CASE("strings and byte blocks round-trip")
{
    const std::string longText(300, 'x'); // two-byte length
    const std::string emoji{"\xf0\x9f\x98\x80"};

    BinaryWriter writer{};
    writer.writeString("");
    writer.writeString(longText);
    writer.writeString(emoji);
    writer.writeBytes({});
    writer.writeBytes(bytes({0x00, 0xff, 0xc3})); // not UTF-8, fine for bytes
    const auto input{writer.take()};

    BinaryReader reader{input};
    CHECK(reader.readString(0).empty());
    CHECK(reader.readString(300) == longText);
    CHECK(reader.readString(4) == emoji);
    CHECK(reader.readBytes(0).empty());
    CHECK(reader.readBytes(3) == bytes({0x00, 0xff, 0xc3}));
    CHECK(reader.remaining() == 0);
}

TEST_CASE("remaining counts the unread bytes")
{
    const auto   input{bytes({0x01, 0x02, 0x03})};
    BinaryReader reader{input};
    CHECK(reader.remaining() == 3);
    reader.readU16();
    CHECK(reader.remaining() == 1);
}

TEST_CASE("every read fails on empty input")
{
    const Bytes  empty{};
    BinaryReader reader{empty};
    CHECK_THROWS_AS(reader.readU8(), DecodeError);
    CHECK_THROWS_AS(reader.readU16(), DecodeError);
    CHECK_THROWS_AS(reader.readU32(), DecodeError);
    CHECK_THROWS_AS(reader.readU64(), DecodeError);
    CHECK_THROWS_AS(reader.readF32(), DecodeError);
    CHECK_THROWS_AS(reader.readVarUint(), DecodeError);
    CHECK_THROWS_AS(reader.readString(10), DecodeError);
    CHECK_THROWS_AS(reader.readBytes(10), DecodeError);
    CHECK_THROWS_AS(reader.readEnum<Color>(), DecodeError);
}

TEST_CASE("input cut at any position fails instead of reading past the end")
{
    const auto full{everyKind()};
    for (std::size_t length{}; length < full.size(); ++length) {
        CAPTURE(length);
        // A copy of exactly that size, so ASan reports any read past it.
        const Bytes  cut{full.begin(), full.begin() + static_cast<std::ptrdiff_t>(length)};
        BinaryReader reader{cut};
        CHECK_THROWS_AS(skipEveryKind(reader), DecodeError);
    }
}

TEST_CASE("an error names the value and where it starts")
{
    const auto   input{bytes({0x01, 0x02, 0x03})};
    BinaryReader reader{input};
    reader.readU8();
    CHECK_THROWS_WITH(
        reader.readU32(),
        Catch::Matchers::ContainsSubstring("u32 at byte 1: needs 4 bytes, 2 left"));
}

TEST_CASE("a length over the limit fails")
{
    BinaryWriter writer{};
    writer.writeString("hello");
    writer.writeBytes(bytes({0x01, 0x02, 0x03}));
    const auto input{writer.take()};

    BinaryReader exact{input};
    CHECK(exact.readString(5) == "hello");
    CHECK(exact.readBytes(3).size() == 3);

    BinaryReader tooLong{input};
    CHECK_THROWS_AS(tooLong.readString(4), DecodeError);
    BinaryReader tooLongBytes{std::span{input}.subspan(6)};
    CHECK_THROWS_AS(tooLongBytes.readBytes(2), DecodeError);
}

TEST_CASE("a length beyond the input fails before allocating")
{
    // Claims 2^64 - 1 bytes; allocating that would throw std::bad_alloc instead of DecodeError.
    BinaryWriter writer{};
    writer.writeVarUint(Max<std::uint64_t>::max());
    writer.writeU8(0x41);
    const auto input{writer.take()};

    BinaryReader strings{input};
    CHECK_THROWS_AS(strings.readString(Max<std::size_t>::max()), DecodeError);
    BinaryReader blocks{input};
    CHECK_THROWS_AS(blocks.readBytes(Max<std::size_t>::max()), DecodeError);

    const auto   shortInput{bytes({0x05, 0x41, 0x42})}; // says 5, has 2
    BinaryReader truncated{shortInput};
    CHECK_THROWS_AS(truncated.readBytes(10), DecodeError);
}

TEST_CASE("varuints that don't fit in 64 bits fail")
{
    // 11 bytes.
    CHECK_THROWS_AS(
        decodeVarUint(bytes({0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01})),
        DecodeError);
    // 10 bytes, but the last one carries more than bit 63.
    CHECK_THROWS_AS(
        decodeVarUint(bytes({0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02})),
        DecodeError);
    // Unterminated.
    CHECK_THROWS_AS(decodeVarUint(bytes({0x80})), DecodeError);
    CHECK_THROWS_AS(decodeVarUint(bytes({0xff, 0xff})), DecodeError);
}

TEST_CASE("varuints not in their shortest form fail")
{
    CHECK_THROWS_AS(decodeVarUint(bytes({0x80, 0x00})), DecodeError);       // 0
    CHECK_THROWS_AS(decodeVarUint(bytes({0xff, 0x00})), DecodeError);       // 127
    CHECK_THROWS_AS(decodeVarUint(bytes({0x80, 0x80, 0x00})), DecodeError); // 0
    CHECK_THROWS_AS(decodeVarUint(bytes({0x81, 0x80, 0x00})), DecodeError); // 1
    CHECK(decodeVarUint(bytes({0x80, 0x01})) == 128);
}

TEST_CASE("valid UTF-8 is accepted at every sequence length boundary")
{
    CHECK(decodeString("\x7f") == "\x7f");                         // U+007F
    CHECK(decodeString("\xc2\x80") == "\xc2\x80");                 // U+0080
    CHECK(decodeString("\xdf\xbf") == "\xdf\xbf");                 // U+07FF
    CHECK(decodeString("\xe0\xa0\x80") == "\xe0\xa0\x80");         // U+0800
    CHECK(decodeString("\xed\x9f\xbf") == "\xed\x9f\xbf");         // U+D7FF, below the surrogates
    CHECK(decodeString("\xee\x80\x80") == "\xee\x80\x80");         // U+E000, above them
    CHECK(decodeString("\xef\xbf\xbf") == "\xef\xbf\xbf");         // U+FFFF
    CHECK(decodeString("\xf0\x90\x80\x80") == "\xf0\x90\x80\x80"); // U+10000
    CHECK(decodeString("\xf4\x8f\xbf\xbf") == "\xf4\x8f\xbf\xbf"); // U+10FFFF
    CHECK(decodeString(std::string_view{"a\0b", 3}) == std::string_view{"a\0b", 3});
}

TEST_CASE("invalid UTF-8 fails")
{
    const std::string_view invalid[]{
        "\x80",                 // continuation byte without a lead
        "\xc3",                 // sequence cut short
        "\xc3\x28",             // lead followed by a non-continuation byte
        "\xc0\xaf",             // overlong '/'
        "\xe0\x80\xaf",         // overlong '/'
        "\xf0\x80\x80\xaf",     // overlong '/'
        "\xed\xa0\x80",         // U+D800, a surrogate
        "\xed\xbf\xbf",         // U+DFFF, a surrogate
        "\xf4\x90\x80\x80",     // U+110000, above the Unicode range
        "\xf8\x88\x80\x80\x80", // the old 5-byte form
        "\xff",
    };
    for (const auto text : invalid) {
        CAPTURE(text);
        CHECK_THROWS_AS(decodeString(text), DecodeError);
    }
}

TEST_CASE("enum values below Count are read")
{
    const auto   input{bytes({0x00, 0x01, 0x02})};
    BinaryReader reader{input};
    CHECK(reader.readEnum<Color>() == Color::Red);
    CHECK(reader.readEnum<Color>() == Color::Green);
    CHECK(reader.readEnum<Color>() == Color::Blue);
    CHECK(reader.remaining() == 0);
}

TEST_CASE("enum values from Count up fail")
{
    for (const int value : {3, 4, 0xff}) {
        CAPTURE(value);
        const auto   input{bytes({0x00, value})};
        BinaryReader reader{input};
        reader.readU8();
        CHECK_THROWS_WITH(
            reader.readEnum<Color>(),
            Catch::Matchers::ContainsSubstring(
                "enum at byte 1: value " + std::to_string(value) + " is not below 3"));
    }
}
