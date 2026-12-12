#pragma once

#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/serialization/wireenum.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace simul::protocol
{

/// @brief Appends values to a byte buffer in Simul's wire format: little-endian integers of fixed
///        width, IEEE 754 floats, LEB128 varuints, and strings and byte blocks prefixed with their
///        length as a varuint.
/// @note The format doesn't depend on the host's endianness or on struct layout; BinaryReader
///       reads it back.
class BinaryWriter
{
public:
    void writeU8(std::uint8_t value);
    void writeU16(std::uint16_t value);
    void writeU32(std::uint32_t value);
    void writeU64(std::uint64_t value);

    /// @brief Writes the float's 32 bits unchanged, so NaN payloads and -0.0 survive.
    void writeF32(float value);

    /// @brief Writes 7 bits per byte, low bits first, in as few bytes as possible (1 to 10).
    void writeVarUint(std::uint64_t value);

    /// @brief Writes the length in bytes as a varuint, then the bytes.
    /// @note Should be UTF-8: BinaryReader::readString() rejects anything else.
    void writeString(std::string_view value);

    /// @brief Writes the length as a varuint, then the bytes.
    void writeBytes(std::span<const std::byte> value);

    /// @brief Writes the enum's value as one byte.
    template <WireEnum E>
    void writeEnum(E value)
    {
        writeU8(static_cast<std::uint8_t>(value));
    }

    /// @brief Moves the written bytes out, leaving the writer empty.
    Bytes take();

private:
    template <typename T>
    void writeLittleEndian(T value);

    Bytes _buffer{};
};

} // namespace simul::protocol
