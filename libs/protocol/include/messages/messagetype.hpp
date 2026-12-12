#pragma once

#include <cstdint>

namespace simul::protocol
{

/// @brief Says which message a frame carries.
/// @note Values are explicit and grouped by feature, so adding a message doesn't renumber the
///       others; changing one needs a PROTOCOL_VERSION bump. 0 is never used.
enum class MessageType : std::uint16_t
{
    // Connection
    Ping          = 0x0001,
    Pong          = 0x0002,
    Disconnect    = 0x0003,
    RequestFailed = 0x0004,

    // Handshake and authentication
    Hello   = 0x0100,
    Welcome = 0x0101,
};

} // namespace simul::protocol
