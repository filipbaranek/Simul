#pragma once

#include <stdexcept>

namespace simul::protocol
{

/// @brief A frame that breaks the framing rules: larger than allowed, or with flags or a reserved
///        byte this version doesn't know.
/// @note Separate from DecodeError (malformed message bytes): code handling a peer's data catches
///       both.
class ProtocolError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

} // namespace simul::protocol
