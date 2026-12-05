#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string_view>

namespace simul::common
{

/// @brief Severity of a log message, lowest first.
enum class Level
{
    Debug,
    Info,
    Warn,
    Error,
    Critical,
    Off,
    Count // keep last
};

/// @brief Area of the code with its own logger and level: one per library or app.
/// @note The SIMUL_LOG_* macros pick it from the source path, see MODULE_PATHS in log.hpp.
enum class Module
{
    Common,
    Protocol,
    Net,
    Server,
    Client,
    Bot,
    Count // keep last
};

inline constexpr std::size_t LEVEL_COUNT{static_cast<std::size_t>(Level::Count)};
inline constexpr std::size_t MODULE_COUNT{static_cast<std::size_t>(Module::Count)};

/// @brief Lowercase name as used in SIMUL_LOG_LEVEL, e.g. "info".
std::string_view toString(Level level);

/// @brief Lowercase name as used in SIMUL_LOG_LEVEL, e.g. "net".
std::string_view toString(Module module);

/// @brief Parses a lowercase level name.
/// @return The level, or std::nullopt if the name is unknown.
std::optional<Level> parseLevel(std::string_view name);

/// @brief Parses a lowercase module name.
/// @return The module, or std::nullopt if the name is unknown.
std::optional<Module> parseModule(std::string_view name);

/// @brief Levels and outputs for Log::init().
class LogConfig
{
public:
    /// @brief Parses a level spec such as "info,net=debug".
    /// @param spec Comma-separated default level and module=level overrides; may be empty.
    /// @throws std::invalid_argument if a level or module name is unknown.
    static LogConfig fromSpec(std::string_view spec);

    /// @brief Parses the level spec in SIMUL_LOG_LEVEL; the defaults if it is unset.
    /// @throws std::invalid_argument if the spec is invalid.
    static LogConfig fromEnv();

    /// @brief Level of modules without an override. Default: Level::Info.
    Level defaultLevel() const;
    void setDefaultLevel(Level level);

    /// @brief Level of @p module: its override, otherwise the default level.
    Level levelFor(Module module) const;
    void setModuleLevel(Module module, Level level);

    /// @brief Whether messages go to stdout. Default: true.
    bool toStdout() const;
    void setToStdout(bool enabled);

    /// @brief Whether messages are formatted and written on a background thread. Default: true.
    bool async() const;
    void setAsync(bool enabled);

private:
    std::map<Module, Level> _moduleLevels{};
    Level                   _defaultLevel{ Level::Info };
    bool                    _toStdout{ true };
    bool                    _async{ true };
};

} // namespace simul::common
