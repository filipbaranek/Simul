#include <simul/protocol/messages/connection.hpp>

#include <utility>

namespace simul::protocol
{

// decode() reads inside braced initializers, whose elements are evaluated left to right, so the
// reads happen in wire order.

Ping::Ping(std::uint32_t nonce, std::uint64_t sentAtUs)
    : _nonce{nonce}
    , _sentAtUs{sentAtUs}
{
}

std::uint32_t Ping::nonce() const
{
    return _nonce;
}

std::uint64_t Ping::sentAtUs() const
{
    return _sentAtUs;
}

void Ping::encode(BinaryWriter& writer) const
{
    writer.writeU32(_nonce);
    writer.writeU64(_sentAtUs);
}

Ping Ping::decode(BinaryReader& reader)
{
    return Ping{reader.readU32(), reader.readU64()};
}

Pong::Pong(std::uint32_t nonce, std::uint64_t echoSentAtUs)
    : _nonce{nonce}
    , _echoSentAtUs{echoSentAtUs}
{
}

std::uint32_t Pong::nonce() const
{
    return _nonce;
}

std::uint64_t Pong::echoSentAtUs() const
{
    return _echoSentAtUs;
}

void Pong::encode(BinaryWriter& writer) const
{
    writer.writeU32(_nonce);
    writer.writeU64(_echoSentAtUs);
}

Pong Pong::decode(BinaryReader& reader)
{
    return Pong{reader.readU32(), reader.readU64()};
}

Disconnect::Disconnect(DisconnectReason reason)
    : _reason{reason}
{
}

DisconnectReason Disconnect::reason() const
{
    return _reason;
}

void Disconnect::encode(BinaryWriter& writer) const
{
    writer.writeEnum(_reason);
}

Disconnect Disconnect::decode(BinaryReader& reader)
{
    return Disconnect{reader.readEnum<DisconnectReason>()};
}

RequestFailed::RequestFailed(RequestId requestId, ErrorCode code, std::string message)
    : _requestId{requestId}
    , _code{code}
    , _message{std::move(message)}
{
}

RequestId RequestFailed::requestId() const
{
    return _requestId;
}

ErrorCode RequestFailed::code() const
{
    return _code;
}

const std::string& RequestFailed::message() const
{
    return _message.value();
}

void RequestFailed::encode(BinaryWriter& writer) const
{
    writer.writeU32(_requestId);
    writer.writeEnum(_code);
    writer.writeString(_message.value());
}

RequestFailed RequestFailed::decode(BinaryReader& reader)
{
    return RequestFailed{
        reader.readU32(),
        reader.readEnum<ErrorCode>(),
        reader.readString(MAX_MESSAGE_LENGTH)};
}

} // namespace simul::protocol
