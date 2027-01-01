#include <simul/protocol/framing/frameencoder.hpp>
#include <simul/protocol/messages/messagecodec.hpp>

#include "protocol/messages/samples.hpp"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using simul::protocol::Frame;
using simul::protocol::FrameEncoder;
using simul::protocol::Message;
using simul::protocol::MessageCodec;
using simul::protocol::Ping;
using simul::protocol::test::sample;

TEMPLATE_LIST_TEST_CASE("a small message becomes one frame of its type", "", Message)
{
    const Message message{sample<TestType>()};
    const auto    frames{FrameEncoder{}.encode(message)};

    REQUIRE(frames.size() == 1);
    const auto body{MessageCodec::encode(message)};
    CHECK(frames[0].header().type() == TestType::TYPE);
    CHECK(frames[0].header().payloadSize() == body.size());
    CHECK(*frames[0].payload() == body);
}

TEST_CASE("the frame limit counts the payload only")
{
    // A Ping's payload is 12 bytes (u32 + u64).
    CHECK(FrameEncoder{12}.encode(Ping{1, 2}).size() == 1);
    CHECK_THROWS_AS(FrameEncoder{11}.encode(Ping{1, 2}), std::length_error);
}

TEST_CASE("the default frame limit is 64 KiB")
{
    STATIC_REQUIRE(Frame::DEFAULT_MAX_PAYLOAD_SIZE == 64 * 1024);
}
