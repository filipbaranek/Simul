#pragma once

#include <simul/protocol/messages/boundedstring.hpp>
#include <simul/protocol/messages/messagetype.hpp>
#include <simul/protocol/serialization/binaryreader.hpp>
#include <simul/protocol/serialization/binarywriter.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace simul::protocol
{

/// @brief First message on a connection, client to server.
/// @note The server must be able to read the version from a Hello of any protocol version, so
///       Hello's type and encoding never change (like Disconnect, its answer to a mismatch).
class Hello
{
public:
    static constexpr MessageType TYPE{MessageType::Hello};
    static constexpr std::size_t MAX_CLIENT_NAME_LENGTH{64};

    Hello() = default;

    /// @param protocolVersion The client's PROTOCOL_VERSION.
    /// @param clientName The client software, e.g. "simul-bot 0.2.0"; for logs.
    /// @throws std::invalid_argument if @p clientName is over MAX_CLIENT_NAME_LENGTH bytes.
    Hello(std::uint16_t protocolVersion, std::string clientName);

    std::uint16_t protocolVersion() const { return _protocolVersion; }
    const std::string& clientName() const { return _clientName.value(); }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed.
    static Hello decode(BinaryReader& reader);

    friend bool operator==(const Hello&, const Hello&) = default;

private:
    std::uint16_t                         _protocolVersion{};
    BoundedString<MAX_CLIENT_NAME_LENGTH> _clientName{};
};

/// @brief The server's answer to a Hello with a supported version.
class Welcome
{
public:
    static constexpr MessageType TYPE{MessageType::Welcome};
    static constexpr std::size_t MAX_SERVER_VERSION_LENGTH{128};

    Welcome() = default;

    /// @param protocolVersion The server's PROTOCOL_VERSION.
    /// @param maxFrameSize Largest frame the server accepts, in bytes.
    /// @param heartbeatIntervalMs How often each side sends a Ping.
    /// @param serverVersion Release and build, e.g. "0.2.0 (3da6716...)"; the smoke tests check
    ///        the build sha in it.
    /// @throws std::invalid_argument if @p serverVersion is over MAX_SERVER_VERSION_LENGTH bytes.
    Welcome(
        std::uint16_t protocolVersion,
        std::uint32_t maxFrameSize,
        std::uint32_t heartbeatIntervalMs,
        std::string   serverVersion);

    std::uint16_t protocolVersion() const { return _protocolVersion; }
    std::uint32_t maxFrameSize() const { return _maxFrameSize; }
    std::uint32_t heartbeatIntervalMs() const { return _heartbeatIntervalMs; }
    const std::string& serverVersion() const { return _serverVersion.value(); }

    void encode(BinaryWriter& writer) const;

    /// @throws DecodeError if the body is malformed.
    static Welcome decode(BinaryReader& reader);

    friend bool operator==(const Welcome&, const Welcome&) = default;

private:
    std::uint16_t                            _protocolVersion{};
    std::uint32_t                            _maxFrameSize{};
    std::uint32_t                            _heartbeatIntervalMs{};
    BoundedString<MAX_SERVER_VERSION_LENGTH> _serverVersion{};
};

} // namespace simul::protocol
