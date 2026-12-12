#pragma once

#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/serialization/wireenum.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace simul::protocol
{

/// @brief Input that doesn't follow the wire format: truncated, too long, or malformed.
class DecodeError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/// @brief Reads values written by BinaryWriter from a byte span, front to back.
/// @note Doesn't own the bytes: they must outlive the reader. Every read either returns a value
///       or throws DecodeError; after an error the reader's state is unspecified. Lengths read
///       from the input are checked before anything is allocated.
class BinaryReader
{
public:
    explicit BinaryReader(std::span<const std::byte> data);

    /// @throws DecodeError if fewer bytes remain than the value needs.
    std::uint8_t readU8();
    std::uint16_t readU16();
    std::uint32_t readU32();
    std::uint64_t readU64();
    float readF32();

    /// @throws DecodeError if the input ends inside the value, the value doesn't fit in 64 bits,
    ///         or it isn't in its shortest form (e.g. 0 as 80 00).
    std::uint64_t readVarUint();

    /// @param maxLength Largest accepted length in bytes (not characters).
    /// @throws DecodeError if the length is over @p maxLength or the remaining input, or the
    ///         string isn't valid UTF-8.
    std::string readString(std::size_t maxLength);

    /// @param maxLength Largest accepted length.
    /// @throws DecodeError if the length is over @p maxLength or the remaining input.
    Bytes readBytes(std::size_t maxLength);

    /// @brief Reads an enum written by BinaryWriter::writeEnum().
    /// @throws DecodeError if no byte remains or the value is not below `E::Count`.
    template <WireEnum E>
    E readEnum()
    {
        return static_cast<E>(readEnumValue(static_cast<std::uint8_t>(E::Count)));
    }

    /// @brief Number of bytes not read yet.
    std::size_t remaining() const;

private:
    // One byte, checked to be below count.
    std::uint8_t readEnumValue(std::uint8_t count);

    // The next count bytes; throws if fewer remain.
    std::span<const std::byte> take(std::size_t count, const char* what);

    // A varuint length followed by that many bytes.
    std::span<const std::byte> takeSized(std::size_t maxLength, const char* what);

    template <typename T>
    T readLittleEndian(const char* what);

    std::span<const std::byte> _data{};
    std::size_t                _position{};
};

} // namespace simul::protocol
