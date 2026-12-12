#pragma once

#include <simul/protocol/messages/connection.hpp>
#include <simul/protocol/messages/handshake.hpp>
#include <simul/protocol/messages/messagetype.hpp>
#include <simul/protocol/serialization/binaryreader.hpp>
#include <simul/protocol/serialization/binarywriter.hpp>

#include <concepts>
#include <type_traits>
#include <variant>

namespace simul::protocol
{

/// @brief A message class: its MessageType, and how its fields are written and read back.
template <typename T>
concept MessageBody =
    std::regular<T>
    && requires(const T& message, BinaryWriter& writer, BinaryReader& reader) {
        { T::TYPE } -> std::convertible_to<MessageType>;
        { message.encode(writer) } -> std::same_as<void>;
        { T::decode(reader) } -> std::same_as<T>;
    };

/// @brief Any message of the protocol.
/// @note A new message is added here and to MessageType; MessageCodec picks it up by itself.
using Message = std::variant<Hello, Welcome, Ping, Pong, Disconnect, RequestFailed>;

/// @brief The type of the message @p message holds.
inline MessageType messageType(const Message& message)
{
    return std::visit(
        [](const auto& body) { return std::remove_cvref_t<decltype(body)>::TYPE; },
        message);
}

} // namespace simul::protocol
