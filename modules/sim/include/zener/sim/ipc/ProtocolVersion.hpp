#pragma once

#include <cstdint>
#include <stdexcept>

namespace zener::sim::ipc {

inline constexpr std::uint32_t protocolVersion = 3;

class ProtocolMismatch : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}
