#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace simul::protocol
{

/// @brief An enum sent as one byte. Its last enumerator is `Count`, so a reader can reject values
///        it doesn't know.
template <typename E>
concept WireEnum =
    std::is_enum_v<E>
    && std::same_as<std::underlying_type_t<E>, std::uint8_t>
    && requires { E::Count; };

} // namespace simul::protocol
