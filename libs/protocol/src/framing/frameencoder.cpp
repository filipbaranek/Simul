#include <simul/protocol/framing/frameencoder.hpp>

#include <simul/protocol/framing/frameheader.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace simul::protocol
{

FrameEncoder::FrameEncoder(std::uint32_t maxFrameSize)
    : _maxFrameSize{maxFrameSize}
{
}

std::vector<Frame> FrameEncoder::encode(const Message& message) const
{
    auto payload{std::make_shared<const Bytes>(MessageCodec::encode(message))};
    // TODO: split larger messages into fragments instead.
    if (payload->size() > _maxFrameSize) {
        throw std::length_error{
            "message of " + std::to_string(payload->size()) + " bytes is over the frame limit "
            + std::to_string(_maxFrameSize)};
    }

    const FrameHeader  header{static_cast<std::uint32_t>(payload->size()), messageType(message)};
    std::vector<Frame> frames{};
    frames.emplace_back(header, std::move(payload));
    return frames;
}

} // namespace simul::protocol
