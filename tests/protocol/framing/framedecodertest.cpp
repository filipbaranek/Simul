#include <simul/protocol/framing/framedecoder.hpp>
#include <simul/protocol/framing/frameencoder.hpp>
#include <simul/protocol/framing/protocolerror.hpp>

#include "protocol/messages/samples.hpp"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <random>
#include <span>
#include <vector>

using simul::protocol::BinaryWriter;
using simul::protocol::Bytes;
using simul::protocol::DecodeError;
using simul::protocol::Disconnect;
using simul::protocol::DisconnectReason;
using simul::protocol::FrameDecoder;
using simul::protocol::FrameEncoder;
using simul::protocol::FrameHeader;
using simul::protocol::Hello;
using simul::protocol::Message;
using simul::protocol::MessageType;
using simul::protocol::Ping;
using simul::protocol::Pong;
using simul::protocol::ProtocolError;
using simul::protocol::test::sample;

namespace
{

// The bytes a connection would send for these messages.
Bytes wire(const std::vector<Message>& messages)
{
    Bytes result{};
    for (const auto& message : messages) {
        for (const auto& frame : FrameEncoder{}.encode(message)) {
            BinaryWriter writer{};
            frame.header().encode(writer);
            const auto headerBytes{writer.take()};
            result.insert(result.end(), headerBytes.begin(), headerBytes.end());
            result.insert(result.end(), frame.payload()->begin(), frame.payload()->end());
        }
    }
    return result;
}

Bytes header(std::uint32_t payloadSize, MessageType type)
{
    BinaryWriter writer{};
    FrameHeader{payloadSize, type}.encode(writer);
    return writer.take();
}

// Every message that is complete so far.
std::vector<Message> drain(FrameDecoder& decoder)
{
    std::vector<Message> messages{};
    while (auto message{decoder.next()}) {
        messages.push_back(std::move(*message));
    }
    return messages;
}

const std::vector<Message> SOME_MESSAGES{
    Hello{1, "bot"},
    Ping{1, 100},
    Pong{1, 100},
    Disconnect{DisconnectReason::ClientQuit},
};

const Bytes SOME_MESSAGES_WIRE{wire(SOME_MESSAGES)};

} // namespace

TEMPLATE_LIST_TEST_CASE("every message survives framing", "", Message)
{
    const Message original{sample<TestType>()};
    FrameDecoder  decoder{};
    decoder.feed(wire({original}));
    CHECK(drain(decoder) == std::vector<Message>{original});
    CHECK(decoder.buffered() == 0);
}

TEST_CASE("several frames in one chunk come out in order")
{
    FrameDecoder decoder{};
    decoder.feed(SOME_MESSAGES_WIRE);
    CHECK(drain(decoder) == SOME_MESSAGES);
    CHECK_FALSE(decoder.next());
}

TEST_CASE("frames fed one byte at a time come out when complete")
{
    FrameDecoder         decoder{};
    std::vector<Message> received{};
    for (const auto byte : SOME_MESSAGES_WIRE) {
        decoder.feed(std::span{&byte, 1});
        for (auto& message : drain(decoder)) {
            received.push_back(std::move(message));
        }
    }
    CHECK(received == SOME_MESSAGES);
    CHECK(decoder.buffered() == 0);
}

TEST_CASE("a header split across two reads waits for the rest")
{
    const auto   input{wire({Ping{7, 8}})};
    const auto   all{std::span<const std::byte>{input}};
    FrameDecoder decoder{};

    decoder.feed(all.first(3));
    CHECK_FALSE(decoder.next());
    CHECK(decoder.buffered() == 3);

    decoder.feed(all.subspan(3));
    CHECK(drain(decoder) == std::vector<Message>{Ping{7, 8}});
}

TEST_CASE("frames survive reads of random sizes")
{
    std::mt19937                       random{42};
    std::uniform_int_distribution<int> chunkSize{1, 40};
    FrameDecoder                       decoder{};
    std::vector<Message>               received{};
    for (std::size_t position{}; position < SOME_MESSAGES_WIRE.size();) {
        const auto size{std::min<std::size_t>(
            static_cast<std::size_t>(chunkSize(random)),
            SOME_MESSAGES_WIRE.size() - position)};
        decoder.feed(std::span{SOME_MESSAGES_WIRE}.subspan(position, size));
        position += size;
        for (auto& message : drain(decoder)) {
            received.push_back(std::move(message));
        }
    }
    CHECK(received == SOME_MESSAGES);
}

TEST_CASE("a frame over the limit fails as soon as its header is complete")
{
    // Only the header arrives: the payload is never needed to reject it.
    FrameDecoder decoder{12};
    decoder.feed(header(13, MessageType::Ping));
    CHECK_THROWS_AS(decoder.next(), ProtocolError);

    FrameDecoder atLimit{12};
    atLimit.feed(wire({Ping{1, 2}}));
    CHECK(drain(atLimit) == std::vector<Message>{Ping{1, 2}});
}

TEST_CASE("a frame header with unknown flags fails")
{
    auto input{wire({Ping{1, 2}})};
    input[6] = std::byte{0x01};
    FrameDecoder decoder{};
    decoder.feed(input);
    CHECK_THROWS_AS(decoder.next(), ProtocolError);
}

TEST_CASE("a payload that isn't a valid message fails")
{
    SECTION("unknown type")
    {
        FrameDecoder decoder{};
        decoder.feed(header(0, static_cast<MessageType>(0xffff)));
        CHECK_THROWS_AS(decoder.next(), DecodeError);
    }
    SECTION("payload too short for its type")
    {
        auto input{header(11, MessageType::Ping)};
        input.resize(input.size() + 11);
        FrameDecoder decoder{};
        decoder.feed(input);
        CHECK_THROWS_AS(decoder.next(), DecodeError);
    }
}

TEST_CASE("buffered counts the bytes not decoded yet")
{
    const auto   input{wire({Ping{1, 2}, Ping{3, 4}})};
    const auto   all{std::span<const std::byte>{input}};
    const auto   oneFrame{FrameHeader::SIZE + 12};
    FrameDecoder decoder{};

    decoder.feed(all.first(oneFrame + 5));
    CHECK(decoder.buffered() == oneFrame + 5);
    CHECK(decoder.next());
    CHECK(decoder.buffered() == 5);
    CHECK_FALSE(decoder.next());

    decoder.feed(all.subspan(oneFrame + 5));
    CHECK(decoder.next());
    CHECK(decoder.buffered() == 0);
}
