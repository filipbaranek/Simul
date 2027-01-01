#pragma once

#include <simul/protocol/framing/frame.hpp>
#include <simul/protocol/messages/message.hpp>

#include <cstdint>
#include <vector>

namespace simul::protocol
{

/// @brief Turns messages into frames to send.
class FrameEncoder
{
public:
    /// @param maxFrameSize Largest payload per frame the receiving peer accepts.
    explicit FrameEncoder(std::uint32_t maxFrameSize = Frame::DEFAULT_MAX_PAYLOAD_SIZE);

    /// @return The frames to send, in order.
    /// @throws std::length_error if the encoded message is larger than maxFrameSize (fragmentation
    ///         isn't implemented yet).
    std::vector<Frame> encode(const Message& message) const;

private:
    std::uint32_t _maxFrameSize{};
};

} // namespace simul::protocol
