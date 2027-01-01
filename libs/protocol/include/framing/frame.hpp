#pragma once

#include <simul/protocol/framing/frameheader.hpp>
#include <simul/protocol/identifiers/types.hpp>

#include <cstdint>

namespace simul::protocol
{

/// @brief One frame ready to send: its header and payload. The payload is shared, so one encoded
///        message can be queued on several connections without copying it.
class Frame
{
public:
    /// @brief Largest payload a peer accepts unless configured otherwise, in bytes.
    static constexpr std::uint32_t DEFAULT_MAX_PAYLOAD_SIZE{64 * 1024};

    /// @throws std::invalid_argument if @p payload is null or its size isn't the header's
    ///         payloadSize.
    Frame(FrameHeader header, SharedBytes payload);

    const FrameHeader& header() const;
    const SharedBytes& payload() const;

private:
    FrameHeader _header{};
    SharedBytes _payload{};
};

} // namespace simul::protocol
