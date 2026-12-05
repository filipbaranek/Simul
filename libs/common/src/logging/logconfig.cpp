#include <simul/common/logging/logconfig.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>

namespace simul::common
{

namespace
{

using namespace std::string_view_literals;

template <typename Enum, std::size_t N>
using NameTable = std::array<std::pair<std::string_view, Enum>, N>;

constexpr NameTable<Level, LEVEL_COUNT> LEVEL_NAMES{{
    {"debug"sv, Level::Debug},
    {"info"sv, Level::Info},
    {"warn"sv, Level::Warn},
    {"error"sv, Level::Error},
    {"critical"sv, Level::Critical},
    {"off"sv, Level::Off},
}};

constexpr NameTable<Module, MODULE_COUNT> MODULE_NAMES{{
    {"common"sv, Module::Common},
    {"protocol"sv, Module::Protocol},
    {"net"sv, Module::Net},
    {"server"sv, Module::Server},
    {"client"sv, Module::Client},
    {"bot"sv, Module::Bot},
}};

// Entry i must hold enum value i and a name, so a missing or misplaced entry fails to compile.
template <typename Enum, std::size_t N>
constexpr bool coversEveryValue(const NameTable<Enum, N>& table)
{
    for (std::size_t i{}; i < N; ++i) {
        if (table[i].first.empty() || table[i].second != static_cast<Enum>(i)) {
            return false;
        }
    }
    return true;
}
static_assert(coversEveryValue(LEVEL_NAMES), "LEVEL_NAMES must name every Level, in order");
static_assert(coversEveryValue(MODULE_NAMES), "MODULE_NAMES must name every Module, in order");

template <typename Enum, std::size_t N>
std::string_view nameOf(const NameTable<Enum, N>& table, Enum value)
{
    const auto index{static_cast<std::size_t>(value)};
    return index < N ? table[index].first : "unknown";
}

template <typename Enum, std::size_t N>
std::optional<Enum> valueOf(const NameTable<Enum, N>& table, std::string_view name)
{
    for (const auto& [candidate, value] : table) {
        if (candidate == name) {
            return value;
        }
    }
    return std::nullopt;
}

// "debug, info, ... or off"
template <typename Enum, std::size_t N>
std::string listNames(const NameTable<Enum, N>& table)
{
    std::string list{};
    for (std::size_t i{}; i < N; ++i) {
        if (i > 0) {
            list += i + 1 == N ? " or " : ", ";
        }
        list += table[i].first;
    }
    return list;
}

std::string_view trim(std::string_view text)
{
    constexpr auto WHITESPACE{" \t"sv};
    const auto     first{text.find_first_not_of(WHITESPACE)};
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last{text.find_last_not_of(WHITESPACE)};
    return text.substr(first, last - first + 1);
}

Level requireLevel(std::string_view name)
{
    if (const auto level{parseLevel(name)}) {
        return *level;
    }
    throw std::invalid_argument(
        "unknown log level '" + std::string{name} + "' (expected " + listNames(LEVEL_NAMES) + ")");
}

Module requireModule(std::string_view name)
{
    if (const auto module{parseModule(name)}) {
        return *module;
    }
    throw std::invalid_argument("unknown log module '" + std::string{name} + "' (expected "
                                + listNames(MODULE_NAMES) + ")");
}

} // namespace

std::string_view toString(Level level)
{
    return nameOf(LEVEL_NAMES, level);
}

std::string_view toString(Module module)
{
    return nameOf(MODULE_NAMES, module);
}

std::optional<Level> parseLevel(std::string_view name)
{
    return valueOf(LEVEL_NAMES, name);
}

std::optional<Module> parseModule(std::string_view name)
{
    return valueOf(MODULE_NAMES, name);
}

LogConfig LogConfig::fromSpec(std::string_view spec)
{
    LogConfig config{};
    while (!spec.empty()) {
        const auto comma{spec.find(',')};
        const auto item{trim(spec.substr(0, comma))};
        spec = comma == std::string_view::npos ? std::string_view{} : spec.substr(comma + 1);
        if (item.empty()) {
            continue;
        }

        const auto equals{item.find('=')};
        if (equals == std::string_view::npos) {
            config.setDefaultLevel(requireLevel(item));
        } else {
            const auto module{requireModule(trim(item.substr(0, equals)))};
            config.setModuleLevel(module, requireLevel(trim(item.substr(equals + 1))));
        }
    }
    return config;
}

LogConfig LogConfig::fromEnv()
{
    const char* spec{std::getenv("SIMUL_LOG_LEVEL")};
    return fromSpec(spec != nullptr ? spec : "");
}

Level LogConfig::defaultLevel() const
{
    return _defaultLevel;
}

void LogConfig::setDefaultLevel(Level level)
{
    _defaultLevel = level;
}

Level LogConfig::levelFor(Module module) const
{
    const auto it{_moduleLevels.find(module)};
    return it != _moduleLevels.end() ? it->second : _defaultLevel;
}

void LogConfig::setModuleLevel(Module module, Level level)
{
    _moduleLevels[module] = level;
}

bool LogConfig::toStdout() const
{
    return _toStdout;
}

void LogConfig::setToStdout(bool enabled)
{
    _toStdout = enabled;
}

bool LogConfig::async() const
{
    return _async;
}

void LogConfig::setAsync(bool enabled)
{
    _async = enabled;
}

} // namespace simul::common
