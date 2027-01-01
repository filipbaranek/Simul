#include <simul/protocol/identifiers/lobbycode.hpp>

#include <algorithm>

namespace simul::protocol
{

std::optional<LobbyCode> LobbyCode::parse(std::string_view text)
{
    if (text.size() != LENGTH) {
        return std::nullopt;
    }
    const auto inAlphabet{[](char c) { return ALPHABET.find(c) != std::string_view::npos; }};
    if (!std::ranges::all_of(text, inAlphabet)) {
        return std::nullopt;
    }

    LobbyCode code{};
    std::ranges::copy(text, code._value.begin());
    return code;
}

std::string LobbyCode::toString() const
{
    return std::string{_value.data(), _value.size()};
}

} // namespace simul::protocol

std::size_t std::hash<simul::protocol::LobbyCode>::operator()(
    const simul::protocol::LobbyCode& code) const noexcept
{
    const std::string_view text{code._value.data(), code._value.size()};
    return std::hash<std::string_view>{}(text);
}
