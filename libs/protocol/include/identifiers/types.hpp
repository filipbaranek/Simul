#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace simul::protocol
{

/// @brief Version of the wire format, sent in the handshake; peers with another version are
///        rejected. Bump on every incompatible change.
inline constexpr std::uint16_t PROTOCOL_VERSION{1};

/// @brief A connected client, assigned by the server and never reused while it runs.
using ClientId = std::uint32_t;

/// @brief A lobby on the server.
using LobbyId = std::uint32_t;

/// @brief Position of a committed operation in a lobby's global order.
using SeqNo = std::uint64_t;

/// @brief Per-object version, bumped by every committed operation on the object.
using Version = std::uint64_t;

/// @brief A client's own counter for the operations it submits.
using ClientOpId = std::uint32_t;

/// @brief Matches a response to the request it answers.
using RequestId = std::uint32_t;

/// @brief A large payload transferred in chunks (import, snapshot).
using TransferId = std::uint32_t;

/// @brief Raw bytes, e.g. an opaque operation payload.
using Bytes = std::vector<std::byte>;

/// @brief Immutable bytes shared without copying, e.g. one payload sent to every lobby member.
using SharedBytes = std::shared_ptr<const Bytes>;

/// @brief An edited object, unique without coordination: the creating client and its own counter.
struct ObjectId
{
    ClientId      origin{};
    std::uint64_t local{};

    friend auto operator<=>(const ObjectId&, const ObjectId&) = default;
};

/// @brief What an operation does to one of its target objects.
enum class TargetAccess : std::uint8_t
{
    Create,
    Modify,
    Delete
};

/// @brief One target object of an operation.
struct ObjectRef
{
    ObjectId     id{};
    TargetAccess access{};
    /// In a submitted operation the version the edit is based on (0 for Create); in a committed
    /// one the object's new version.
    Version      version{};

    friend bool operator==(const ObjectRef&, const ObjectRef&) = default;
};

/// @brief A lobby member as shown to the others.
struct MemberInfo
{
    ClientId      clientId{};
    std::string   displayName{};
    std::uint32_t colorRgba{};

    friend bool operator==(const MemberInfo&, const MemberInfo&) = default;
};

} // namespace simul::protocol

template <>
struct std::hash<simul::protocol::ObjectId>
{
    std::size_t operator()(const simul::protocol::ObjectId& id) const noexcept
    {
        // boost::hash_combine: std::hash of an integer is the identity in libstdc++, so the two
        // parts are mixed rather than XORed (which would map {a, b} and {b, a} to the same value).
        std::size_t seed{std::hash<std::uint64_t>{}(id.local)};
        seed ^= std::hash<simul::protocol::ClientId>{}(id.origin) + 0x9e3779b97f4a7c15
                + (seed << 6) + (seed >> 2);
        return seed;
    }
};
