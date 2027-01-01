#include <simul/protocol/framing/framedecoder.hpp>

#include <simul/protocol/framing/frameheader.hpp>
#include <simul/protocol/framing/protocolerror.hpp>
#include <simul/protocol/messages/messagecodec.hpp>
#include <simul/protocol/serialization/binaryreader.hpp>

#include <string>

namespace simul::protocol
{

FrameDecoder::FrameDecoder(std::uint32_t maxFrameSize)
    : _maxFrameSize{maxFrameSize}
{
    // Room for the largest frame, so the buffer rarely has to grow while receiving.
    _buffer.reserve(FrameHeader::SIZE + _maxFrameSize);
}

void FrameDecoder::feed(std::span<const std::byte> data)
{
    // Drop the decoded bytes first, so the buffer holds at most one partial frame plus the new
    // data instead of growing for the connection's lifetime.
    _buffer.erase(_buffer.begin(), _buffer.begin() + static_cast<std::ptrdiff_t>(_position));
    _position = 0;
    _buffer.insert(_buffer.end(), data.begin(), data.end());
}

std::optional<Message> FrameDecoder::next()
{
    const auto unread{std::span<const std::byte>{_buffer}.subspan(_position)};
    if (unread.size() < FrameHeader::SIZE) {
        return std::nullopt;
    }

    BinaryReader headerReader{unread.first(FrameHeader::SIZE)};
    const auto   header{FrameHeader::decode(headerReader)};
    if (header.payloadSize() > _maxFrameSize) {
        throw ProtocolError{
            "frame of " + std::to_string(header.payloadSize()) + " bytes is over the limit "
            + std::to_string(_maxFrameSize)};
    }
    if (unread.size() - FrameHeader::SIZE < header.payloadSize()) {
        return std::nullopt;
    }

    const auto payload{unread.subspan(FrameHeader::SIZE, header.payloadSize())};
    Message    message{MessageCodec::decode(header.type(), payload)};
    _position += FrameHeader::SIZE + header.payloadSize();
    return message;
}

std::size_t FrameDecoder::buffered() const
{
    return _buffer.size() - _position;
}

} // namespace simul::protocol
