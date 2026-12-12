#pragma once

#include <simul/protocol/identifiers/types.hpp>
#include <simul/protocol/messages/boundedstring.hpp>
#include <simul/protocol/messages/codes.hpp>
#include <simul/protocol/messages/messagetype.hpp>
#include <simul/protocol/serialization/binaryreader.hpp>
#include <simul/protocol/serialization/binarywriter.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace simul::protocol
{

/// @brief Heartbeat and round-trip probe, sent in both directions; answered with a Pong.
class Ping
{
public:
    static constexpr MessageType TYPE{MessageType::Ping};

    Ping() = default;

    /// @param nonce Copied into the Pong, to match it with this Ping.
    /// @param sentAtUs Sender's clock in microseconds; only the sender interprets it.
    Ping(std::uint32_t nonce, std::uint64_t sentAtUs);

    std::uint32_t nonce() const { return _nonce; }
    std::uint64_t sentAtUs() const { return _sentAtUs; }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed.
    static Ping decode(BinaryReader& reader);

    friend bool operator==(const Ping&, const Ping&) = default;

private:
    std::uint32_t _nonce{};
    std::uint64_t _sentAtUs{};
};

/// @brief The answer to a Ping, echoing its values.
class Pong
{
public:
    static constexpr MessageType TYPE{MessageType::Pong};

    Pong() = default;
    Pong(std::uint32_t nonce, std::uint64_t echoSentAtUs);

    std::uint32_t nonce() const { return _nonce; }
    std::uint64_t echoSentAtUs() const { return _echoSentAtUs; }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed.
    static Pong decode(BinaryReader& reader);

    friend bool operator==(const Pong&, const Pong&) = default;

private:
    std::uint32_t _nonce{};
    std::uint64_t _echoSentAtUs{};
};

/// @brief Sent by either side just before it closes the connection.
/// @note Also the server's answer to an unsupported protocol version, so its type and encoding
///       never change.
class Disconnect
{
public:
    static constexpr MessageType TYPE{MessageType::Disconnect};

    Disconnect() = default;
    explicit Disconnect(DisconnectReason reason);

    DisconnectReason reason() const { return _reason; }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed or the reason unknown.
    static Disconnect decode(BinaryReader& reader);

    friend bool operator==(const Disconnect&, const Disconnect&) = default;

private:
    DisconnectReason _reason{};
};

/// @brief The server's negative answer to any request that carries a RequestId.
class RequestFailed
{
public:
    static constexpr MessageType TYPE{MessageType::RequestFailed};
    static constexpr std::size_t MAX_MESSAGE_LENGTH{512};

    RequestFailed() = default;

    /// @param message Details for logs and the user; may be empty.
    /// @throws std::invalid_argument if @p message is over MAX_MESSAGE_LENGTH bytes.
    RequestFailed(RequestId requestId, ErrorCode code, std::string message);

    RequestId requestId() const { return _requestId; }
    ErrorCode code() const { return _code; }
    const std::string& message() const { return _message.value(); }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed or the code unknown.
    static RequestFailed decode(BinaryReader& reader);

    friend bool operator==(const RequestFailed&, const RequestFailed&) = default;

private:
    RequestId                         _requestId{};
    ErrorCode                         _code{};
    BoundedString<MAX_MESSAGE_LENGTH> _message{};
};

} // namespace simul::protocol
