#pragma once

#include <cstdint>

namespace simul::protocol
{

/// @brief Why a connection ended or a member left a lobby.
/// @note Append only: a peer rejects values it doesn't know.
enum class DisconnectReason : std::uint8_t
{
    ClientQuit,         ///< The client closed the connection on purpose.
    ServerShutdown,     ///< The server is stopping.
    HeartbeatTimeout,   ///< Nothing received from the peer for too long.
    ProtocolViolation,  ///< The peer sent something malformed or not allowed in its state.
    UnsupportedVersion, ///< Hello carried a protocol version the server doesn't speak.
    AuthFailed,         ///< Login was rejected.
    Kicked,             ///< Removed by the server or an administrator.
    SlowConsumer,       ///< The peer didn't read fast enough and its send queue overflowed.
    IoError,            ///< The connection broke (reset, unreachable); never sent by the peer.
    Count               // keep last
};

/// @brief Why a request failed (RequestFailed, later also responses such as AuthResponse).
/// @note Append only, like DisconnectReason. Each feature adds the codes it needs.
enum class ErrorCode : std::uint8_t
{
    Internal,       ///< An unexpected failure on the server.
    InvalidRequest, ///< The request is malformed or not allowed in the session's current state.
    Count           // keep last
};

} // namespace simul::protocol
