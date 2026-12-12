#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace simul::protocol
{

/// @brief A string of at most Limit bytes, the most a peer accepts for that field. Checked at
///        construction, so an over-long string fails on the sender, not on the receiving peer.
template <std::size_t Limit>
class BoundedString
{
public:
    static constexpr std::size_t MAX_LENGTH{Limit};

    BoundedString() = default;

    /// @throws std::invalid_argument if @p value is over MAX_LENGTH bytes.
    explicit BoundedString(std::string value)
        : _value{std::move(value)}
    {
        if (_value.size() > MAX_LENGTH) {
            throw std::invalid_argument{
                "string of " + std::to_string(_value.size()) + " bytes is over the limit "
                + std::to_string(MAX_LENGTH)};
        }
    }

    const std::string& value() const { return _value; }

    friend bool operator==(const BoundedString&, const BoundedString&) = default;

private:
    std::string _value{};
};

} // namespace simul::protocol
