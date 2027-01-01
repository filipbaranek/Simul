#include <simul/protocol/framing/frame.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>

using simul::protocol::Bytes;
using simul::protocol::Frame;
using simul::protocol::FrameHeader;
using simul::protocol::MessageType;
using simul::protocol::SharedBytes;

TEST_CASE("a frame keeps its header and shares its payload")
{
    const auto  payload{std::make_shared<const Bytes>(Bytes(3, std::byte{0x2a}))};
    const Frame frame{FrameHeader{3, MessageType::Ping}, payload};
    CHECK(frame.header() == FrameHeader{3, MessageType::Ping});
    CHECK(frame.payload() == payload);
}

TEST_CASE("a frame whose payload doesn't match its header is rejected")
{
    const auto payload{std::make_shared<const Bytes>(Bytes(3, std::byte{0x2a}))};
    CHECK_THROWS_AS((Frame{FrameHeader{4, MessageType::Ping}, payload}), std::invalid_argument);
    CHECK_THROWS_AS(
        (Frame{FrameHeader{0, MessageType::Ping}, SharedBytes{}}),
        std::invalid_argument);
}
