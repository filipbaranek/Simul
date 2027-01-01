#pragma once

#include <simul/protocol/messages/messagetype.hpp>
#include <simul/protocol/serialization/binaryreader.hpp>
#include <simul/protocol/serialization/binarywriter.hpp>

#include <cstddef>
#include <cstdint>

namespace simul::protocol
{

/// @brief The fixed part in front of every frame's payload:
///        [u32 payloadSize][u16 type][u8 flags][u8 reserved], little-endian.
class FrameHeader
{
public:
    /// @brief Bytes an encoded header takes.
    static constexpr std::size_t SIZE{8};

    FrameHeader() = default;

    /// @param payloadSize Bytes after the header, not counting the header itself.
    FrameHeader(std::uint32_t payloadSize, MessageType type);

    std::uint32_t payloadSize() const;
    MessageType type() const;

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if fewer than SIZE bytes remain.
    /// @throws ProtocolError if the flags or the reserved byte aren't zero.
    static FrameHeader decode(BinaryReader& reader);

    friend bool operator==(const FrameHeader&, const FrameHeader&) = default;

private:
    std::uint32_t _payloadSize{};
    MessageType   _type{};
};

} // namespace simul::protocol
