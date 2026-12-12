#include <simul/protocol/messages/messagecodec.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace simul::protocol
{

namespace
{

using Decoder = Message (*)(BinaryReader&);

struct DecoderEntry
{
    MessageType type{};
    Decoder     decode{};
};

template <std::size_t I>
using Alternative = std::variant_alternative_t<I, Message>;

template <MessageBody T>
Message decodeAs(BinaryReader& reader)
{
    return T::decode(reader);
}

// One entry per alternative of Message, so a new message needs no change here.
template <std::size_t... I>
constexpr auto makeDecoders(std::index_sequence<I...>)
{
    return std::array{DecoderEntry{Alternative<I>::TYPE, &decodeAs<Alternative<I>>}...};
}

constexpr auto DECODERS{makeDecoders(std::make_index_sequence<std::variant_size_v<Message>>{})};

consteval bool typesAreUnique()
{
    for (std::size_t i{}; i < DECODERS.size(); ++i) {
        for (std::size_t j{i + 1}; j < DECODERS.size(); ++j) {
            if (DECODERS[i].type == DECODERS[j].type) {
                return false;
            }
        }
    }
    return true;
}

static_assert(typesAreUnique(), "two messages have the same MessageType");

std::string describe(MessageType type)
{
    return "message type " + std::to_string(static_cast<unsigned>(type));
}

} // namespace

Bytes MessageCodec::encode(const Message& message)
{
    BinaryWriter writer{};
    std::visit([&writer](const auto& body) { body.encode(writer); }, message);
    return writer.take();
}

Message MessageCodec::decode(MessageType type, std::span<const std::byte> body)
{
    const auto entry{std::ranges::find(DECODERS, type, &DecoderEntry::type)};
    if (entry == DECODERS.end()) {
        throw DecodeError{"unknown " + describe(type)};
    }

    BinaryReader reader{body};
    Message      message{entry->decode(reader)};
    if (reader.remaining() != 0) {
        throw DecodeError{
            describe(type) + ": trailing bytes after the body ("
            + std::to_string(reader.remaining()) + ")"};
    }
    return message;
}

} // namespace simul::protocol
