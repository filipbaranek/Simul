#include <simul/protocol/serialization/binarywriter.hpp>

#include <bit>
#include <limits>
#include <utility>

namespace simul::protocol
{

static_assert(std::numeric_limits<float>::is_iec559 && sizeof(float) == sizeof(std::uint32_t),
              "the wire format needs 32-bit IEEE 754 floats");

template <typename T>
void BinaryWriter::writeLittleEndian(T value)
{
    // Shifts work on the value, not its memory, so the result is the same on any host.
    for (std::size_t i{}; i < sizeof(T); ++i) {
        _buffer.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xff));
    }
}

void BinaryWriter::writeU8(std::uint8_t value)
{
    writeLittleEndian(value);
}

void BinaryWriter::writeU16(std::uint16_t value)
{
    writeLittleEndian(value);
}

void BinaryWriter::writeU32(std::uint32_t value)
{
    writeLittleEndian(value);
}

void BinaryWriter::writeU64(std::uint64_t value)
{
    writeLittleEndian(value);
}

void BinaryWriter::writeF32(float value)
{
    writeU32(std::bit_cast<std::uint32_t>(value));
}

void BinaryWriter::writeVarUint(std::uint64_t value)
{
    constexpr std::uint64_t PAYLOAD_MASK{0x7f};
    constexpr std::uint8_t  CONTINUATION{0x80};

    while (value > PAYLOAD_MASK) {
        writeU8(static_cast<std::uint8_t>((value & PAYLOAD_MASK) | CONTINUATION));
        value >>= 7;
    }
    writeU8(static_cast<std::uint8_t>(value));
}

void BinaryWriter::writeString(std::string_view value)
{
    writeBytes(std::as_bytes(std::span{value}));
}

void BinaryWriter::writeBytes(std::span<const std::byte> value)
{
    writeVarUint(value.size());
    _buffer.insert(_buffer.end(), value.begin(), value.end());
}

Bytes BinaryWriter::take()
{
    return std::exchange(_buffer, {});
}

} // namespace simul::protocol
