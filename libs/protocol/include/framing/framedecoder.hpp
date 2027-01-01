#pragma once

#include <simul/protocol/framing/frame.hpp>
#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/message.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace simul::protocol
{

/// @brief Turns received bytes into messages. The bytes may arrive in any pieces: a frame split
///        over several reads, or several frames in one read.
/// @note After an exception the decoder's state is unspecified: close the connection.
class FrameDecoder
{
public:
    /// @param maxFrameSize Largest payload per frame this side accepts.
    explicit FrameDecoder(std::uint32_t maxFrameSize = Frame::DEFAULT_MAX_PAYLOAD_SIZE);

    /// @brief Appends received bytes; next() decodes them.
    void feed(std::span<const std::byte> data);

    /// @brief The next complete message, or std::nullopt until more bytes are fed.
    /// @note Call it until it returns std::nullopt after every feed(): the size limit is checked
    ///       as soon as a frame's header is complete, before its payload has to be buffered.
    /// @throws ProtocolError if a frame is over maxFrameSize or its header has non-zero flags or
    ///         reserved byte.
    /// @throws DecodeError if a payload isn't a valid message of the header's type.
    std::optional<Message> next();

    /// @brief Bytes fed but not returned as messages yet.
    std::size_t buffered() const;

private:
    Bytes         _buffer{};
    std::size_t   _position{}; // start of the bytes in _buffer not decoded yet
    std::uint32_t _maxFrameSize{};
};

} // namespace simul::protocol
