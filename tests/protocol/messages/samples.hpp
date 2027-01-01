#pragma once

#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/message.hpp>

#include <cstdint>
#include <limits>

namespace simul::protocol::test
{

/// @brief A value of message @p T with no field at its default, so a round trip catches a field
///        that encode() or decode() leaves out. A message without one doesn't compile.
template <typename T>
T sample()
{
    static_assert(sizeof(T) == 0, "add a sample<T>() specialisation for the new message");
    return T{};
}

template <>
inline Hello sample<Hello>()
{
    return Hello{PROTOCOL_VERSION, "simul-tests \xc5\xbe"};
}

template <>
inline Welcome sample<Welcome>()
{
    return Welcome{PROTOCOL_VERSION, 65536, 5000, "0.2.0 (3da6716)"};
}

template <>
inline Ping sample<Ping>()
{
    return Ping{0xdeadbeef, std::numeric_limits<std::uint64_t>::max()};
}

template <>
inline Pong sample<Pong>()
{
    return Pong{0xdeadbeef, 0x0102030405060708};
}

template <>
inline Disconnect sample<Disconnect>()
{
    return Disconnect{DisconnectReason::UnsupportedVersion};
}

template <>
inline RequestFailed sample<RequestFailed>()
{
    return RequestFailed{42, ErrorCode::InvalidRequest, "not in a lobby"};
}

} // namespace simul::protocol::test
