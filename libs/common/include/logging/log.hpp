#pragma once

#include <simul/common/logging/logconfig.hpp>

#include <spdlog/logger.h>

#include <array>
#include <cstddef>
#include <ostream>
#include <sstream>
#include <string_view>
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

/// @brief One message being written with <<; passed to the logger when the LogLine is destroyed,
///        i.e. at the end of the statement that created it.
/// @note Created by the SIMUL_LOG_* macros, which skip it entirely when the level is disabled.
class LogLine
{
public:
    LogLine(spdlog::logger& logger, spdlog::level::level_enum level, spdlog::source_loc location);
    ~LogLine();
    LogLine(const LogLine&) = delete;
    LogLine& operator=(const LogLine&) = delete;

    /// @brief The stream the message is written to.
    std::ostream& stream();

private:
    std::ostringstream        _stream{};
    spdlog::source_loc        _location{};
    spdlog::logger*           _logger{};
    spdlog::level::level_enum _level{};
};

/// @brief A source folder and the module its code logs to.
struct ModulePath
{
    std::string_view path{};
    Module           module{};
};

/// @brief Where code may live and which module it logs to; see "Repository layout" in README.md.
/// @note A path matches as whole folder names anywhere in the file's path, so it also covers
///       headers seen through the build tree (build/<preset>/libs/net/prefixed-include/...) and
///       Simul built as a subdirectory of another project.
inline constexpr std::array MODULE_PATHS{
    ModulePath{"libs/common/", Module::Common},
    ModulePath{"libs/protocol/", Module::Protocol},
    ModulePath{"libs/net/", Module::Net},
    ModulePath{"libs/server-core/", Module::Server},
    ModulePath{"libs/client/", Module::Client},
    ModulePath{"apps/simul-server/", Module::Server},
    ModulePath{"apps/simul-bot/", Module::Bot},
    ModulePath{"tests/common/", Module::Common},
    ModulePath{"tests/protocol/", Module::Protocol},
    ModulePath{"tests/net/", Module::Net},
    ModulePath{"tests/server-core/", Module::Server},
    ModulePath{"tests/client/", Module::Client},
};

/// @brief Module of the source file @p file according to MODULE_PATHS.
/// @return The module of the match that starts last in @p file (the folder closest to the file),
///         or Module::Count if nothing matches.
constexpr Module findModule(std::string_view file)
{
    Module      found{Module::Count};
    std::size_t foundAt{};
    for (const auto& [path, module] : MODULE_PATHS) {
        for (
            auto at{file.rfind(path)}; at != std::string_view::npos;
            at = at > 0 ? file.rfind(path, at - 1) : std::string_view::npos) {
            // Whole folder names only: "mylibs/net/" is not "libs/net/".
            if (at == 0 || file[at - 1] == '/') {
                if (found == Module::Count || at > foundAt) {
                    found = module;
                    foundAt = at;
                }
                break;
            }
        }
    }
    return found;
}

namespace detail
{

// Never defined: moduleFromPath() calls it only for an unmapped path, which makes the compile fail
// with this name in the error message.
void sourceFileIsNotInModulePaths();

consteval Module moduleFromPath(std::string_view file)
{
    const Module module{findModule(file)};
    if (module == Module::Count) {
        sourceFileIsNotInModulePaths();
    }
    return module;
}

// Turns the stream expression into void, so both branches of the macro's ?: have the same type.
class Voidify
{
public:
    void operator&(std::ostream&) const {}
};

} // namespace detail

} // namespace simul::common

/// @brief Logs to @p module at spdlog @p level:
///        SIMUL_LOG_AT(Module::Net, spdlog::level::info) << "connected " << endpoint;
/// @note When the level is disabled, nothing after the macro is evaluated. @p module is evaluated
///       twice.
// clang-format off
#define SIMUL_LOG_AT(module, level)                                                                \
    !::simul::common::Log::get(module).should_log(level)                                           \
        ? static_cast<void>(0)                                                                     \
        : ::simul::common::detail::Voidify{} & ::simul::common::LogLine{                           \
              ::simul::common::Log::get(module),                                                   \
              level,                                                                               \
              ::spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}}.stream()
// clang-format on

/// @brief Module of the file the macro is used in; a compile error outside MODULE_PATHS.
#define SIMUL_LOG_MODULE ::simul::common::detail::moduleFromPath(__FILE__)

/// @brief Logs to the module of the current file, e.g. SIMUL_LOG_INFO << "connected " << endpoint;
#define SIMUL_LOG_DEBUG SIMUL_LOG_AT(SIMUL_LOG_MODULE, ::spdlog::level::debug)
#define SIMUL_LOG_INFO SIMUL_LOG_AT(SIMUL_LOG_MODULE, ::spdlog::level::info)
#define SIMUL_LOG_WARN SIMUL_LOG_AT(SIMUL_LOG_MODULE, ::spdlog::level::warn)
#define SIMUL_LOG_ERROR SIMUL_LOG_AT(SIMUL_LOG_MODULE, ::spdlog::level::err)
#define SIMUL_LOG_CRITICAL SIMUL_LOG_AT(SIMUL_LOG_MODULE, ::spdlog::level::critical)

/// @brief Logs to an explicit module, e.g. SIMUL_LOG_INFO_TO(Module::Client) << "connected";
/// @note For code outside MODULE_PATHS and for the rare message that belongs to another module.
#define SIMUL_LOG_DEBUG_TO(module) SIMUL_LOG_AT(module, ::spdlog::level::debug)
#define SIMUL_LOG_INFO_TO(module) SIMUL_LOG_AT(module, ::spdlog::level::info)
#define SIMUL_LOG_WARN_TO(module) SIMUL_LOG_AT(module, ::spdlog::level::warn)
#define SIMUL_LOG_ERROR_TO(module) SIMUL_LOG_AT(module, ::spdlog::level::err)
#define SIMUL_LOG_CRITICAL_TO(module) SIMUL_LOG_AT(module, ::spdlog::level::critical)
