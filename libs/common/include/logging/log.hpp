#pragma once

#include <simul/common/logging/logconfig.hpp>

#include <spdlog/logger.h>

#include <vector>

namespace simul::common
{

/// @brief Process-wide logging: one spdlog logger per Module, all sharing the same sinks.
/// @note Log through the SIMUL_LOG_* macros rather than calling get() directly.
class Log
{
public:
    Log() = delete;

    /// @brief Creates the loggers, replacing any previous setup.
    /// @param config Levels and outputs.
    /// @param extraSinks Sinks used in addition to stdout.
    /// @note Not thread-safe: no other thread may log during init() or shutdown().
    static void init(const LogConfig& config, std::vector<spdlog::sink_ptr> extraSinks = {});

    /// @brief Flushes queued messages and destroys the loggers.
    /// @note Logging is a no-op until the next init().
    static void shutdown();

    /// @brief Logger of @p module, or a no-op logger if not initialized.
    static spdlog::logger& get(Module module);

    /// @brief Changes the level of @p module at runtime. Thread-safe.
    static void setLevel(Module module, Level level);
};

} // namespace simul::common

/// @brief Logs a message of @p module at spdlog @p level, e.g.
///        SIMUL_LOG_AT(Module::Net, spdlog::level::info, "connected {}", endpoint).
/// @note Unlike SPDLOG_LOGGER_*, the arguments are not evaluated when the level is disabled.
#define SIMUL_LOG_AT(module, level, ...)                                                            \
    do {                                                                                            \
        ::spdlog::logger& simul_log_logger_{::simul::common::Log::get(module)};                     \
        if (simul_log_logger_.should_log(level)) {                                                  \
            simul_log_logger_.log(                                                                  \
                ::spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, level, __VA_ARGS__);     \
        }                                                                                           \
    } while (false)

/// @brief SIMUL_LOG_AT() at a fixed level, e.g. SIMUL_LOG_INFO(Module::Net, "connected {}", endpoint).
#define SIMUL_LOG_DEBUG(module, ...) SIMUL_LOG_AT(module, ::spdlog::level::debug, __VA_ARGS__)
#define SIMUL_LOG_INFO(module, ...) SIMUL_LOG_AT(module, ::spdlog::level::info, __VA_ARGS__)
#define SIMUL_LOG_WARN(module, ...) SIMUL_LOG_AT(module, ::spdlog::level::warn, __VA_ARGS__)
#define SIMUL_LOG_ERROR(module, ...) SIMUL_LOG_AT(module, ::spdlog::level::err, __VA_ARGS__)
#define SIMUL_LOG_CRITICAL(module, ...) SIMUL_LOG_AT(module, ::spdlog::level::critical, __VA_ARGS__)
