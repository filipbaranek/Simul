#include <simul/protocol/messages/handshake.hpp>

#include <utility>

namespace simul::protocol
{

// decode() reads inside braced initializers, whose elements are evaluated left to right, so the
// reads happen in wire order.

Hello::Hello(std::uint16_t protocolVersion, std::string clientName)
    : _protocolVersion{protocolVersion}
    , _clientName{std::move(clientName)}
{
}

std::uint16_t Hello::protocolVersion() const
{
    return _protocolVersion;
}

const std::string& Hello::clientName() const
{
    return _clientName.value();
}

void Hello::encode(BinaryWriter& writer) const
{
    writer.writeU16(_protocolVersion);
    writer.writeString(_clientName.value());
}

Hello Hello::decode(BinaryReader& reader)
{
    return Hello{reader.readU16(), reader.readString(MAX_CLIENT_NAME_LENGTH)};
}

Welcome::Welcome(
    std::uint16_t protocolVersion,
    std::uint32_t maxFrameSize,
    std::uint32_t heartbeatIntervalMs,
    std::string   serverVersion)
    : _protocolVersion{protocolVersion}
    , _maxFrameSize{maxFrameSize}
    , _heartbeatIntervalMs{heartbeatIntervalMs}
    , _serverVersion{std::move(serverVersion)}
{
}

std::uint16_t Welcome::protocolVersion() const
{
    return _protocolVersion;
}

std::uint32_t Welcome::maxFrameSize() const
{
    return _maxFrameSize;
}

std::uint32_t Welcome::heartbeatIntervalMs() const
{
    return _heartbeatIntervalMs;
}

const std::string& Welcome::serverVersion() const
{
    return _serverVersion.value();
}

void Welcome::encode(BinaryWriter& writer) const
{
    writer.writeU16(_protocolVersion);
    writer.writeU32(_maxFrameSize);
    writer.writeU32(_heartbeatIntervalMs);
    writer.writeString(_serverVersion.value());
}

Welcome Welcome::decode(BinaryReader& reader)
{
    return Welcome{
        reader.readU16(),
        reader.readU32(),
        reader.readU32(),
        reader.readString(MAX_SERVER_VERSION_LENGTH)};
}

} // namespace simul::protocol
