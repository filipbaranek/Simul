#include <simul/common/logging/logconfig.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstddef>
#include <cstdlib>
#include <stdexcept>

using simul::common::kLevelCount;
using simul::common::kModuleCount;
using simul::common::Level;
using simul::common::LogConfig;
using simul::common::Module;
using simul::common::parseLevel;
using simul::common::parseModule;
using simul::common::toString;

TEST_CASE("level and module names round-trip")
{
    for (std::size_t i{}; i < kLevelCount; ++i) {
        const auto level{static_cast<Level>(i)};
        CHECK(parseLevel(toString(level)) == level);
    }
    for (std::size_t i{}; i < kModuleCount; ++i) {
        const auto module{static_cast<Module>(i)};
        CHECK(parseModule(toString(module)) == module);
    }
}

TEST_CASE("unknown names are not parsed")
{
    CHECK_FALSE(parseLevel("trace"));
    CHECK_FALSE(parseLevel("INFO"));
    CHECK_FALSE(parseLevel(""));
    CHECK_FALSE(parseModule("metrics"));
}

TEST_CASE("Count has no name")
{
    CHECK(toString(Level::Count) == "unknown");
    CHECK(toString(Module::Count) == "unknown");
    CHECK_FALSE(parseLevel("unknown"));
}

TEST_CASE("an empty spec gives the defaults")
{
    const auto config{LogConfig::fromSpec("")};
    CHECK(config.defaultLevel() == Level::Info);
    for (std::size_t i{}; i < kModuleCount; ++i) {
        CHECK(config.levelFor(static_cast<Module>(i)) == Level::Info);
    }
    CHECK(config.toStdout());
    CHECK(config.async());
}

TEST_CASE("a spec sets the default level and module overrides")
{
    const auto config{LogConfig::fromSpec("warn,net=debug, lobby = error ,")};
    CHECK(config.defaultLevel() == Level::Warn);
    CHECK(config.levelFor(Module::Net) == Level::Debug);
    CHECK(config.levelFor(Module::Lobby) == Level::Error);
    CHECK(config.levelFor(Module::Server) == Level::Warn);
}

TEST_CASE("module overrides alone keep the default level")
{
    const auto config{LogConfig::fromSpec("auth=off")};
    CHECK(config.defaultLevel() == Level::Info);
    CHECK(config.levelFor(Module::Auth) == Level::Off);
}

TEST_CASE("an invalid spec throws and names the bad value")
{
    using Catch::Matchers::ContainsSubstring;

    CHECK_THROWS_WITH(LogConfig::fromSpec("verbose"), ContainsSubstring("'verbose'"));
    CHECK_THROWS_WITH(LogConfig::fromSpec("metrics=debug"), ContainsSubstring("'metrics'"));
    CHECK_THROWS_WITH(LogConfig::fromSpec("net=loud"), ContainsSubstring("'loud'"));
    CHECK_THROWS_AS(LogConfig::fromSpec("net="), std::invalid_argument);
    CHECK_THROWS_AS(LogConfig::fromSpec("=debug"), std::invalid_argument);
}

TEST_CASE("fromEnv reads SIMUL_LOG_LEVEL")
{
    ::setenv("SIMUL_LOG_LEVEL", "error,client=debug", 1);
    const auto config{LogConfig::fromEnv()};
    ::unsetenv("SIMUL_LOG_LEVEL");

    CHECK(config.defaultLevel() == Level::Error);
    CHECK(config.levelFor(Module::Client) == Level::Debug);
    CHECK(LogConfig::fromEnv().defaultLevel() == Level::Info);
}
