#include <simul/common/logging/log.hpp>

#include <catch2/catch_test_macros.hpp>
#include <spdlog/sinks/ringbuffer_sink.h>

#include <cstddef>
#include <iomanip>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using simul::common::findModule;
using simul::common::Level;
using simul::common::Log;
using simul::common::LogConfig;
using simul::common::Module;

namespace
{

using RingSink = spdlog::sinks::ringbuffer_sink_mt;

struct Captured
{
    std::string               logger{};
    spdlog::level::level_enum level{};
    std::string               message{};
    std::string               file{};
    int                       line{};
};

std::vector<Captured> captured(RingSink& sink)
{
    std::vector<Captured> result{};
    for (const auto& msg : sink.last_raw()) {
        result.push_back({std::string{msg.logger_name.data(), msg.logger_name.size()}, msg.level,
                          std::string{msg.payload.data(), msg.payload.size()},
                          msg.source.filename != nullptr ? msg.source.filename : "",
                          msg.source.line});
    }
    return result;
}

// Synchronous, so a message is in the sink when the macro returns.
LogConfig testConfig(std::string_view spec = "")
{
    auto config{LogConfig::fromSpec(spec)};
    config.setToStdout(false);
    config.setAsync(false);
    return config;
}

// Captures the log output of one test.
class CapturingLog
{
public:
    explicit CapturingLog(const LogConfig& config) : _sink{std::make_shared<RingSink>(100)}
    {
        Log::init(config, {_sink});
    }
    ~CapturingLog() { Log::shutdown(); }
    CapturingLog(const CapturingLog&) = delete;
    CapturingLog& operator=(const CapturingLog&) = delete;

    std::vector<Captured> messages() const { return captured(*_sink); }

private:
    std::shared_ptr<RingSink> _sink;
};

} // namespace

TEST_CASE("a message reaches the sink with its module name and call site")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_INFO_TO(Module::Net) << "connected " << "203.0.113.5" << ':' << 7777;

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].logger == "net");
    CHECK(messages[0].level == spdlog::level::info);
    CHECK(messages[0].message == "connected 203.0.113.5:7777");
    CHECK(messages[0].file.ends_with("logtest.cpp"));
    CHECK(messages[0].line > 0);
}

TEST_CASE("without an explicit module the file's path picks it")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_WARN << "from tests/common/";

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].logger == "common");
    CHECK(messages[0].level == spdlog::level::warn);
}

TEST_CASE("each message starts with a fresh stream")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_INFO << std::hex << 255 << ' ' << std::fixed << std::setprecision(2) << 1.5;
    SIMUL_LOG_INFO << 255 << ' ' << 1.5;

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 2);
    CHECK(messages[0].message == "ff 1.50");
    CHECK(messages[1].message == "255 1.5");
}

TEST_CASE("a log statement works as the body of an if without braces")
{
    CapturingLog log{testConfig()};
    const bool   first{false};

    // Must compile without a dangling-else warning and keep the else with the outer if.
    if (first)
        SIMUL_LOG_INFO << "first";
    else
        SIMUL_LOG_INFO << "second";

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].message == "second");
}

TEST_CASE("levels are filtered per module")
{
    CapturingLog log{testConfig("warn,net=debug")};
    SIMUL_LOG_DEBUG_TO(Module::Net) << "net debug";
    SIMUL_LOG_INFO_TO(Module::Server) << "server info";
    SIMUL_LOG_WARN_TO(Module::Server) << "server warn";

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 2);
    CHECK(messages[0].message == "net debug");
    CHECK(messages[1].message == "server warn");
}

TEST_CASE("setLevel changes one module's level at runtime")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_DEBUG_TO(Module::Protocol) << "hidden";
    Log::setLevel(Module::Protocol, Level::Debug);
    SIMUL_LOG_DEBUG_TO(Module::Protocol) << "shown";
    SIMUL_LOG_DEBUG_TO(Module::Server) << "still hidden";
    Log::setLevel(Module::Protocol, Level::Off);
    SIMUL_LOG_CRITICAL_TO(Module::Protocol) << "hidden by off";

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].message == "shown");
}

TEST_CASE("nothing after the macro is evaluated when the level is off")
{
    CapturingLog log{testConfig()};
    int          calls{};
    auto         expensive{[&calls] { return ++calls; }};

    SIMUL_LOG_DEBUG << "value " << expensive();
    SIMUL_LOG_DEBUG_TO(Module::Net) << "value " << expensive();
    CHECK(calls == 0);
    SIMUL_LOG_INFO << "value " << expensive();
    CHECK(calls == 1);
}

TEST_CASE("logging before init and after shutdown does nothing")
{
    SIMUL_LOG_ERROR_TO(Module::Bot) << "before init";
    Log::setLevel(Module::Bot, Level::Debug);
    CHECK_FALSE(Log::get(Module::Bot).should_log(spdlog::level::critical));

    {
        CapturingLog log{testConfig()};
        SIMUL_LOG_ERROR_TO(Module::Bot) << "inside";
        CHECK(log.messages().size() == 1);
    }

    SIMUL_LOG_ERROR_TO(Module::Bot) << "after shutdown";
    CHECK_FALSE(Log::get(Module::Bot).should_log(spdlog::level::critical));
}

TEST_CASE("init replaces the previous setup and shutdown can run twice")
{
    auto first{std::make_shared<RingSink>(10)};
    auto second{std::make_shared<RingSink>(10)};

    Log::init(testConfig(), {first});
    Log::init(testConfig(), {second});
    SIMUL_LOG_INFO << "to the second sink";
    Log::shutdown();
    Log::shutdown();

    CHECK(captured(*first).empty());
    CHECK(captured(*second).size() == 1);
}

TEST_CASE("async logging writes out every queued message on shutdown")
{
    constexpr int MESSAGE_COUNT{500};
    auto          sink{std::make_shared<RingSink>(static_cast<std::size_t>(MESSAGE_COUNT))};
    auto          config{testConfig()};
    config.setAsync(true);

    Log::init(config, {sink});
    for (int i{}; i < MESSAGE_COUNT; ++i) {
        SIMUL_LOG_INFO << "message " << i;
    }
    Log::shutdown();

    const auto messages{captured(*sink)};
    REQUIRE(messages.size() == static_cast<std::size_t>(MESSAGE_COUNT));
    CHECK(messages.front().message == "message 0");
    CHECK(messages.back().message == "message 499");
}

TEST_CASE("the module is found from the source path")
{
    // Sources and headers in the repo, absolute or relative.
    STATIC_REQUIRE(findModule("/home/u/Simul/libs/net/src/connection/connection.cpp")
                   == Module::Net);
    STATIC_REQUIRE(findModule("libs/protocol/include/codec/codec.hpp") == Module::Protocol);
    STATIC_REQUIRE(findModule("/src/apps/simul-server/src/main.cpp") == Module::Server);
    STATIC_REQUIRE(findModule("/src/apps/simul-bot/src/main.cpp") == Module::Bot);
    STATIC_REQUIRE(findModule("/home/u/Simul/tests/server-core/lobby/lobbytest.cpp")
                   == Module::Server);

    // A header seen through the include prefix in the build tree.
    STATIC_REQUIRE(
        findModule("/home/u/Simul/build/release/libs/server-core/prefixed-include/simul/"
                   "server-core/lobby/lobby.hpp")
        == Module::Server);

    // Simul as a submodule of another project, inside folders whose names look like ours.
    STATIC_REQUIRE(findModule("/home/u/SurfaceEditor/external/simul/libs/client/src/client.cpp")
                   == Module::Client);
    STATIC_REQUIRE(findModule("/home/u/libs/net/work/Simul/libs/client/src/client.cpp")
                   == Module::Client);
}

TEST_CASE("a path outside the table has no module")
{
    STATIC_REQUIRE(findModule("/home/u/SurfaceEditor/Plugins/Collaboration/plugin.cpp")
                   == Module::Count);
    STATIC_REQUIRE(findModule("/home/u/Simul/tests/smoketest.cpp") == Module::Count);
    STATIC_REQUIRE(findModule("/home/u/mylibs/net/src/x.cpp") == Module::Count);
    STATIC_REQUIRE(findModule("") == Module::Count);
}
