#include <simul/protocol/serialization/binaryreader.hpp>

#include <bit>
#include <string_view>

namespace simul::protocol
{

namespace
{

constexpr std::size_t   MAX_VARUINT_BYTES{10}; // ceil(64 / 7)
constexpr std::uint64_t PAYLOAD_MASK{0x7f};
constexpr std::uint8_t  CONTINUATION{0x80};

[[noreturn]] void fail(const char* what, std::size_t position, std::string_view problem)
{
    throw DecodeError{
        std::string{what} + " at byte " + std::to_string(position) + ": " + std::string{problem}};
}

// Well-formed UTF-8 per RFC 3629: no overlong forms, no surrogates (U+D800..U+DFFF), nothing above
// U+10FFFF.
bool isValidUtf8(std::span<const std::byte> text)
{
    std::size_t i{};
    while (i < text.size()) {
        const auto lead{std::to_integer<std::uint8_t>(text[i])};
        if (lead < 0x80) {
            ++i;
            continue;
        }

        std::size_t   length{};
        std::uint32_t codePoint{};
        std::uint32_t smallest{}; // below this the sequence is overlong
        if ((lead & 0xe0) == 0xc0) {
            length = 2;
            codePoint = lead & 0x1fu;
            smallest = 0x80;
        } else if ((lead & 0xf0) == 0xe0) {
            length = 3;
            codePoint = lead & 0x0fu;
            smallest = 0x800;
        } else if ((lead & 0xf8) == 0xf0) {
            length = 4;
            codePoint = lead & 0x07u;
            smallest = 0x10000;
        } else {
            return false; // a continuation byte or 0xf8..0xff
        }

        if (text.size() - i < length) {
            return false;
        }
        for (std::size_t k{1}; k < length; ++k) {
            const auto next{std::to_integer<std::uint8_t>(text[i + k])};
            if ((next & 0xc0) != 0x80) {
                return false;
            }
            codePoint = (codePoint << 6) | (next & 0x3fu);
        }
        if (codePoint < smallest || codePoint > 0x10ffff
            || (codePoint >= 0xd800 && codePoint <= 0xdfff)) {
            return false;
        }
        i += length;
    }
    return true;
}

} // namespace

BinaryReader::BinaryReader(std::span<const std::byte> data)
    : _data{data}
{
}

template <typename T>
T BinaryReader::readLittleEndian(const char* what)
{
    const auto bytes{take(sizeof(T), what)};
    T          value{};
    for (std::size_t i{}; i < sizeof(T); ++i) {
        value |= static_cast<T>(std::to_integer<T>(bytes[i]) << (8 * i));
    }
    return value;
}

std::uint8_t BinaryReader::readU8()
{
    return readLittleEndian<std::uint8_t>("u8");
}

std::uint16_t BinaryReader::readU16()
{
    return readLittleEndian<std::uint16_t>("u16");
}

std::uint32_t BinaryReader::readU32()
{
    return readLittleEndian<std::uint32_t>("u32");
}

std::uint64_t BinaryReader::readU64()
{
    return readLittleEndian<std::uint64_t>("u64");
}

float BinaryReader::readF32()
{
    return std::bit_cast<float>(readLittleEndian<std::uint32_t>("f32"));
}

std::uint64_t BinaryReader::readVarUint()
{
    const std::size_t start{_position};
    std::uint64_t     value{};
    for (std::size_t i{}; i < MAX_VARUINT_BYTES; ++i) {
        const auto byte{readLittleEndian<std::uint8_t>("varuint")};
        const auto payload{byte & PAYLOAD_MASK};
        // The 10th byte holds only bit 63.
        if (i == MAX_VARUINT_BYTES - 1 && payload > 1) {
            fail("varuint", start, "value does not fit in 64 bits");
        }
        value |= payload << (7 * i);
        if ((byte & CONTINUATION) == 0) {
            // A zero last byte adds nothing, so a shorter encoding exists.
            if (i > 0 && byte == 0) {
                fail("varuint", start, "not in its shortest form");
            }
            return value;
        }
    }
    fail("varuint", start, "longer than 10 bytes");
}

std::string BinaryReader::readString(std::size_t maxLength)
{
    const std::size_t start{_position};
    const auto        bytes{takeSized(maxLength, "string")};
    if (!isValidUtf8(bytes)) {
        fail("string", start, "not valid UTF-8");
    }
    return std::string{reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

Bytes BinaryReader::readBytes(std::size_t maxLength)
{
    const auto bytes{takeSized(maxLength, "bytes")};
    return Bytes{bytes.begin(), bytes.end()};
}

std::uint8_t BinaryReader::readEnumValue(std::uint8_t count)
{
    const std::size_t  start{_position};
    const std::uint8_t value{readLittleEndian<std::uint8_t>("enum")};
    if (value >= count) {
        fail(
            "enum",
            start,
            "value " + std::to_string(value) + " is not below " + std::to_string(count));
    }
    return value;
}

std::size_t BinaryReader::remaining() const
{
    return _data.size() - _position;
}

std::span<const std::byte> BinaryReader::take(std::size_t count, const char* what)
{
    if (count > remaining()) {
        fail(
            what,
            _position,
            "needs " + std::to_string(count) + " bytes, " + std::to_string(remaining()) + " left");
    }
    const auto bytes{_data.subspan(_position, count)};
    _position += count;
    return bytes;
}

std::span<const std::byte> BinaryReader::takeSized(std::size_t maxLength, const char* what)
{
    const std::size_t   start{_position};
    const std::uint64_t length{readVarUint()};
    if (length > maxLength) {
        fail(
            what,
            start,
            "length " + std::to_string(length) + " is over the limit " + std::to_string(maxLength));
    }
    return take(static_cast<std::size_t>(length), what);
}

} // namespace simul::protocol
