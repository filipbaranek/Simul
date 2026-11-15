#include <simul/common/logging/log.hpp>

#include <catch2/catch_test_macros.hpp>
#include <spdlog/sinks/ringbuffer_sink.h>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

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
    explicit CapturingLog(const LogConfig& config) : m_sink{std::make_shared<RingSink>(100)}
    {
        Log::init(config, {m_sink});
    }
    ~CapturingLog() { Log::shutdown(); }
    CapturingLog(const CapturingLog&) = delete;
    CapturingLog& operator=(const CapturingLog&) = delete;

    std::vector<Captured> messages() const { return captured(*m_sink); }

private:
    std::shared_ptr<RingSink> m_sink;
};

} // namespace

TEST_CASE("a message reaches the sink with its module name and call site")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_INFO(Module::Net, "connected {}:{}", "203.0.113.5", 7777);

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].logger == "net");
    CHECK(messages[0].level == spdlog::level::info);
    CHECK(messages[0].message == "connected 203.0.113.5:7777");
    CHECK(messages[0].file.ends_with("logtest.cpp"));
    CHECK(messages[0].line > 0);
}

TEST_CASE("levels are filtered per module")
{
    CapturingLog log{testConfig("warn,net=debug")};
    SIMUL_LOG_DEBUG(Module::Net, "net debug");
    SIMUL_LOG_INFO(Module::Server, "server info");
    SIMUL_LOG_WARN(Module::Server, "server warn");

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 2);
    CHECK(messages[0].message == "net debug");
    CHECK(messages[1].message == "server warn");
}

TEST_CASE("setLevel changes one module's level at runtime")
{
    CapturingLog log{testConfig()};
    SIMUL_LOG_DEBUG(Module::Lobby, "hidden");
    Log::setLevel(Module::Lobby, Level::Debug);
    SIMUL_LOG_DEBUG(Module::Lobby, "shown");
    SIMUL_LOG_DEBUG(Module::Server, "still hidden");
    Log::setLevel(Module::Lobby, Level::Off);
    SIMUL_LOG_CRITICAL(Module::Lobby, "hidden by off");

    const auto messages{log.messages()};
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].message == "shown");
}

TEST_CASE("arguments are not evaluated when the level is off")
{
    CapturingLog log{testConfig()};
    int  calls{};
    auto expensive{[&calls] { return ++calls; }};

    SIMUL_LOG_DEBUG(Module::Net, "value {}", expensive());
    CHECK(calls == 0);
    SIMUL_LOG_INFO(Module::Net, "value {}", expensive());
    CHECK(calls == 1);
}

TEST_CASE("logging before init and after shutdown does nothing")
{
    SIMUL_LOG_ERROR(Module::Auth, "before init");
    Log::setLevel(Module::Auth, Level::Debug);
    CHECK_FALSE(Log::get(Module::Auth).should_log(spdlog::level::critical));

    {
        CapturingLog log{testConfig()};
        SIMUL_LOG_ERROR(Module::Auth, "inside");
        CHECK(log.messages().size() == 1);
    }

    SIMUL_LOG_ERROR(Module::Auth, "after shutdown");
    CHECK_FALSE(Log::get(Module::Auth).should_log(spdlog::level::critical));
}

TEST_CASE("init replaces the previous setup and shutdown can run twice")
{
    auto first{std::make_shared<RingSink>(10)};
    auto second{std::make_shared<RingSink>(10)};

    Log::init(testConfig(), {first});
    Log::init(testConfig(), {second});
    SIMUL_LOG_INFO(Module::Client, "to the second sink");
    Log::shutdown();
    Log::shutdown();

    CHECK(captured(*first).empty());
    CHECK(captured(*second).size() == 1);
}

TEST_CASE("async logging writes out every queued message on shutdown")
{
    constexpr int count{500};
    auto          sink{std::make_shared<RingSink>(static_cast<std::size_t>(count))};
    auto          config{testConfig()};
    config.setAsync(true);

    Log::init(config, {sink});
    for (int i{}; i < count; ++i) {
        SIMUL_LOG_INFO(Module::Server, "message {}", i);
    }
    Log::shutdown();

    const auto messages{captured(*sink)};
    REQUIRE(messages.size() == static_cast<std::size_t>(count));
    CHECK(messages.front().message == "message 0");
    CHECK(messages.back().message == "message 499");
}
