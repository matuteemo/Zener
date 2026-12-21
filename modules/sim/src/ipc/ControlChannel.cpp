#include <zener/sim/ipc/ControlChannel.hpp>

#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <system_error>

namespace zener::sim::ipc {

namespace {

using FrameHeader = std::uint32_t;

[[noreturn]] void failChannel(const char* what, int error)
{
    throw ControlChannelError(std::string(what) + ": " + std::generic_category().message(error));
}

void sendAll(int fd, std::string_view bytes)
{
    while (!bytes.empty()) {
        const auto sent = ::send(fd, bytes.data(), bytes.size(), MSG_NOSIGNAL);
        if (sent >= 0) {
            bytes.remove_prefix(static_cast<std::size_t>(sent));
        } else if (errno != EINTR) {
            failChannel("cannot send a control message", errno);
        }
    }
}

bool readMore(int fd, std::string& buffered, int flags)
{
    std::array<char, 65536> chunk;
    for (;;) {
        const auto received = recv(fd, chunk.data(), chunk.size(), flags);
        if (received > 0) {
            buffered.append(chunk.data(), static_cast<std::size_t>(received));
            return true;
        }
        if (received == 0) {
            throw ControlChannelError(buffered.empty() ? "the peer closed the control channel"
                                                       : "the peer closed the control channel inside a frame");
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return false;
        }
        if (errno != EINTR) {
            failChannel("cannot receive a control message", errno);
        }
    }
}

std::optional<std::string> takeFrame(std::string& buffered)
{
    FrameHeader payloadBytes = 0;
    if (buffered.size() < sizeof(payloadBytes)) {
        return std::nullopt;
    }
    std::memcpy(&payloadBytes, buffered.data(), sizeof(payloadBytes));
    if (payloadBytes > maxFrameBytes) {
        throw ControlChannelError("a control frame is larger than the limit");
    }
    const auto frameBytes = sizeof(payloadBytes) + payloadBytes;
    if (buffered.size() < frameBytes) {
        return std::nullopt;
    }
    std::string payload = buffered.substr(sizeof(payloadBytes), payloadBytes);
    buffered.erase(0, frameBytes);
    return payload;
}

}

std::pair<ControlChannel, ControlChannel> ControlChannel::createPair()
{
    std::array<int, 2> descriptors{};
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, descriptors.data()) != 0) {
        failChannel("cannot create the control channel", errno);
    }
    return {ControlChannel{descriptors[0]}, ControlChannel{descriptors[1]}};
}

ControlChannel::ControlChannel(int fd) noexcept : descriptor(fd) {}

ControlChannel::ControlChannel(ControlChannel&& other) noexcept
    : descriptor(std::exchange(other.descriptor, -1)), buffered(std::move(other.buffered))
{
}

ControlChannel& ControlChannel::operator=(ControlChannel&& other) noexcept
{
    std::swap(descriptor, other.descriptor);
    std::swap(buffered, other.buffered);
    return *this;
}

ControlChannel::~ControlChannel()
{
    if (descriptor >= 0) {
        close(descriptor);
    }
}

int ControlChannel::fd() const noexcept
{
    return descriptor;
}

void ControlChannel::send(const ControlMessage& message)
{
    const std::string payload = encode(message);
    if (payload.size() > maxFrameBytes) {
        throw ControlChannelError("the control message is larger than the frame limit");
    }
    const auto payloadBytes = static_cast<FrameHeader>(payload.size());
    std::string frame(sizeof(payloadBytes), '\0');
    std::memcpy(frame.data(), &payloadBytes, sizeof(payloadBytes));
    sendAll(descriptor, frame + payload);
}

ControlMessage ControlChannel::receive()
{
    for (;;) {
        if (const auto payload = takeFrame(buffered)) {
            return decode(*payload);
        }
        readMore(descriptor, buffered, 0);
    }
}

std::optional<ControlMessage> ControlChannel::tryReceive()
{
    for (;;) {
        if (const auto payload = takeFrame(buffered)) {
            return decode(*payload);
        }
        if (!readMore(descriptor, buffered, MSG_DONTWAIT)) {
            return std::nullopt;
        }
    }
}

}
