#include <simul/protocol/framing/frameheader.hpp>

#include <simul/protocol/framing/protocolerror.hpp>

#include <string>

namespace simul::protocol
{

FrameHeader::FrameHeader(std::uint32_t payloadSize, MessageType type)
    : _payloadSize{payloadSize}
    , _type{type}
{
}

std::uint32_t FrameHeader::payloadSize() const
{
    return _payloadSize;
}

MessageType FrameHeader::type() const
{
    return _type;
}

void FrameHeader::encode(BinaryWriter& writer) const
{
    writer.writeU32(_payloadSize);
    writer.writeU16(static_cast<std::uint16_t>(_type));
    // TODO: FRAGMENT and LAST flags with a stream id for fragmented messages.
    writer.writeU8(0); // flags
    writer.writeU8(0); // reserved
}

FrameHeader FrameHeader::decode(BinaryReader& reader)
{
    const std::uint32_t payloadSize{reader.readU32()};
    // Any value is accepted here; MessageCodec rejects types it doesn't know.
    const auto          type{static_cast<MessageType>(reader.readU16())};
    const std::uint8_t  flags{reader.readU8()};
    const std::uint8_t  reserved{reader.readU8()};
    if (flags != 0) {
        throw ProtocolError{"frame has unknown flags " + std::to_string(flags)};
    }
    if (reserved != 0) {
        throw ProtocolError{"frame has a non-zero reserved byte " + std::to_string(reserved)};
    }
    return FrameHeader{payloadSize, type};
}

} // namespace simul::protocol
