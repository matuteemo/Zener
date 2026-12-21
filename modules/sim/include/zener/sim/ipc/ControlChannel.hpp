#pragma once

#include <zener/sim/ipc/ControlProtocol.hpp>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace zener::sim::ipc {

inline constexpr std::size_t maxFrameBytes = 16U * 1024U * 1024U;

class ControlChannelError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ControlChannel {
public:
    static std::pair<ControlChannel, ControlChannel> createPair();

    explicit ControlChannel(int fd) noexcept;
    ControlChannel(ControlChannel&& other) noexcept;
    ControlChannel& operator=(ControlChannel&& other) noexcept;
    ControlChannel(const ControlChannel&) = delete;
    ControlChannel& operator=(const ControlChannel&) = delete;
    ~ControlChannel();

    int fd() const noexcept;
    void send(const ControlMessage& message);
    ControlMessage receive();
    std::optional<ControlMessage> tryReceive();

private:
    int descriptor{-1};
    std::string buffered;
};

}
