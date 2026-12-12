#pragma once

#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/message.hpp>
#include <simul/protocol/messages/messagetype.hpp>

#include <cstddef>
#include <span>

namespace simul::protocol
{

/// @brief Turns messages into body bytes and back. The type and length travel in the frame
///        header, not in the body.
class MessageCodec
{
public:
    MessageCodec() = delete;

    /// @brief The body of @p message.
    static Bytes encode(const Message& message);

    /// @param type The message type from the frame header.
    /// @param body Exactly one message body.
    /// @throws DecodeError if @p type is unknown, the body is malformed, or bytes are left after
    ///         it.
    static Message decode(MessageType type, std::span<const std::byte> body);
};

} // namespace simul::protocol
