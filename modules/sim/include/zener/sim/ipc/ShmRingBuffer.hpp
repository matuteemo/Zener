#pragma once

#include <zener/sim/ipc/ProtocolVersion.hpp>
#include <zener/sim/ipc/StreamSample.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>

namespace zener::sim::ipc {

inline constexpr std::uint32_t ringMagic = 0x5A52494EU;

struct RingIdentity {
    std::uint32_t magic{0};
    std::uint32_t version{0};
    std::uint64_t capacity{0};
};

class InvalidRing : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct RingHeader;

class ShmRingBuffer {
public:
    static std::size_t requiredBytes(std::size_t capacity);
    static ShmRingBuffer create(int fd, std::size_t capacity);
    static ShmRingBuffer attach(int fd);

    ShmRingBuffer(ShmRingBuffer&& other) noexcept;
    ShmRingBuffer& operator=(ShmRingBuffer&& other) noexcept;
    ShmRingBuffer(const ShmRingBuffer&) = delete;
    ShmRingBuffer& operator=(const ShmRingBuffer&) = delete;
    ~ShmRingBuffer();

    std::size_t capacity() const noexcept;
    bool push(const StreamSample& sample) noexcept;
    std::optional<StreamSample> pop() noexcept;
    std::uint64_t droppedCount() const noexcept;

    void publishStatus(const RunStatus& status) noexcept;
    std::optional<RunStatus> readStatus() const noexcept;

private:
    ShmRingBuffer(RingHeader* mapped, std::size_t slots) noexcept;

    StreamSample* slotAt(std::uint64_t index) const noexcept;
    void unmap() noexcept;

    RingHeader* header{nullptr};
    std::size_t slotCount{0};
};

}
