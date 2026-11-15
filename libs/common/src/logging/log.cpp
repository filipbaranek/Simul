#include <simul/common/logging/log.hpp>

#include <spdlog/async_logger.h>
#include <spdlog/details/thread_pool.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>

namespace simul::common
{

namespace
{

constexpr std::size_t kAsyncQueueSize{8192};
// e.g. "2026-11-15 20:31:02.123 info     [net] connected (connection.cpp:42)"
constexpr auto        kPattern{"%Y-%m-%d %H:%M:%S.%e %^%-8l%$ [%n] %v (%s:%#)"};

std::array<std::shared_ptr<spdlog::logger>, kModuleCount> s_loggers{};
std::shared_ptr<spdlog::details::thread_pool>             s_threadPool{};

spdlog::level::level_enum toSpdlog(Level level)
{
    switch (level) {
    case Level::Debug:
        return spdlog::level::debug;
    case Level::Info:
        return spdlog::level::info;
    case Level::Warn:
        return spdlog::level::warn;
    case Level::Error:
        return spdlog::level::err;
    case Level::Critical:
        return spdlog::level::critical;
    case Level::Off:
    case Level::Count:
        return spdlog::level::off;
    }
    return spdlog::level::off;
}

spdlog::logger* loggerFor(Module module)
{
    const auto index{static_cast<std::size_t>(module)};
    return index < kModuleCount ? s_loggers[index].get() : nullptr;
}

spdlog::logger& nullLogger()
{
    // No sinks and level off: drops everything without formatting.
    static spdlog::logger logger{[] {
        spdlog::logger created{"null"};
        created.set_level(spdlog::level::off);
        return created;
    }()};
    return logger;
}

} // namespace

void Log::init(const LogConfig& config, std::vector<spdlog::sink_ptr> extraSinks)
{
    shutdown();

    std::vector<spdlog::sink_ptr> sinks{std::move(extraSinks)};
    if (config.toStdout()) {
        sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    }
    for (const auto& sink : sinks) {
        sink->set_pattern(kPattern);
    }

    if (config.async()) {
        s_threadPool = std::make_shared<spdlog::details::thread_pool>(kAsyncQueueSize, 1);
    }

    for (std::size_t i{}; i < kModuleCount; ++i) {
        const auto                      module{static_cast<Module>(i)};
        std::string                     name{toString(module)};
        std::shared_ptr<spdlog::logger> logger{};
        if (config.async()) {
            // A full queue drops the oldest messages rather than block the caller (on the server,
            // the network thread).
            logger = std::make_shared<spdlog::async_logger>(
                std::move(name), sinks.begin(), sinks.end(), s_threadPool,
                spdlog::async_overflow_policy::overrun_oldest);
        } else {
            logger = std::make_shared<spdlog::logger>(std::move(name), sinks.begin(), sinks.end());
        }
        logger->set_level(toSpdlog(config.levelFor(module)));
        s_loggers[i] = std::move(logger);
    }
}

void Log::shutdown()
{
    for (auto& logger : s_loggers) {
        if (logger) {
            logger->flush();
            logger.reset();
        }
    }
    // The pool's destructor drains the queue and joins its thread.
    s_threadPool.reset();
}

spdlog::logger& Log::get(Module module)
{
    spdlog::logger* logger{loggerFor(module)};
    return logger != nullptr ? *logger : nullLogger();
}

void Log::setLevel(Module module, Level level)
{
    if (spdlog::logger* logger{loggerFor(module)}) {
        logger->set_level(toSpdlog(level));
    }
}

} // namespace simul::common
