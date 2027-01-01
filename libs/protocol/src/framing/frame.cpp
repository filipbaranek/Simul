#include <simul/protocol/framing/frame.hpp>

#include <stdexcept>
#include <string>
#include <utility>

namespace simul::protocol
{

Frame::Frame(FrameHeader header, SharedBytes payload)
    : _header{header}
    , _payload{std::move(payload)}
{
    if (!_payload) {
        throw std::invalid_argument{"frame payload is null"};
    }
    if (_payload->size() != _header.payloadSize()) {
        throw std::invalid_argument{
            "frame payload has " + std::to_string(_payload->size()) + " bytes, the header says "
            + std::to_string(_header.payloadSize())};
    }
}

const FrameHeader& Frame::header() const
{
    return _header;
}

const SharedBytes& Frame::payload() const
{
    return _payload;
}

} // namespace simul::protocol
