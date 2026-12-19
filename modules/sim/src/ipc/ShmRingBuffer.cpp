#include <zener/sim/ipc/ShmRingBuffer.hpp>

#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstddef>
#include <limits>
#include <new>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace zener::sim::ipc {

struct alignas(64) RingHeader {
    RingIdentity identity;
    alignas(64) std::atomic<std::uint64_t> head;
    alignas(64) std::atomic<std::uint64_t> tail;
    alignas(64) std::atomic<std::uint64_t> dropped;
    std::atomic<double> percentRealTime;
    std::atomic<std::uint32_t> state;
};

static_assert(std::is_standard_layout_v<RingHeader>);
static_assert(offsetof(RingHeader, identity) == 0);
static_assert(sizeof(RingHeader) % alignof(StreamSample) == 0);
static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
static_assert(std::atomic<double>::is_always_lock_free);
static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
static_assert(sizeof(std::size_t) == sizeof(std::uint64_t));

namespace {

std::size_t mappedBytes(std::size_t capacity) noexcept
{
    return sizeof(RingHeader) + capacity * sizeof(StreamSample);
}

[[noreturn]] void failSystemCall(const char* what)
{
    throw std::system_error(errno, std::generic_category(), what);
}

RingHeader* mapRegion(int fd, std::size_t bytes)
{
    void* memory = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (memory == MAP_FAILED) {
        failSystemCall("cannot map the ring");
    }
    return static_cast<RingHeader*>(memory);
}

std::size_t regionSize(int fd)
{
    struct stat status {};
    if (fstat(fd, &status) != 0) {
        failSystemCall("cannot inspect the ring");
    }
    return static_cast<std::size_t>(status.st_size);
}

RingIdentity readIdentity(int fd)
{
    if (regionSize(fd) < sizeof(RingHeader)) {
        throw InvalidRing("the shared region is smaller than the ring header");
    }
    RingIdentity identity;
    if (pread(fd, &identity, sizeof(identity), 0) != static_cast<ssize_t>(sizeof(identity))) {
        failSystemCall("cannot read the ring header");
    }
    return identity;
}

std::size_t validatedCapacity(int fd, const RingIdentity& identity)
{
    if (identity.magic != ringMagic) {
        throw InvalidRing("the shared region is not a sample ring");
    }
    if (identity.version != protocolVersion) {
        throw ProtocolMismatch("the ring uses protocol version " + std::to_string(identity.version));
    }
    const auto capacity = static_cast<std::size_t>(identity.capacity);
    if (regionSize(fd) < ShmRingBuffer::requiredBytes(capacity)) {
        throw InvalidRing("the shared region is smaller than the ring capacity");
    }
    return capacity;
}

}

std::size_t ShmRingBuffer::requiredBytes(std::size_t capacity)
{
    constexpr auto largest = (std::numeric_limits<std::size_t>::max() - sizeof(RingHeader)) / sizeof(StreamSample);
    if (capacity == 0 || capacity > largest) {
        throw InvalidRing("the ring capacity is out of range");
    }
    return mappedBytes(capacity);
}

ShmRingBuffer ShmRingBuffer::create(int fd, std::size_t capacity)
{
    const auto bytes = requiredBytes(capacity);
    if (ftruncate(fd, static_cast<off_t>(bytes)) != 0) {
        failSystemCall("cannot size the ring");
    }
    auto* header = new (mapRegion(fd, bytes)) RingHeader{};
    header->identity = {ringMagic, protocolVersion, capacity};
    return ShmRingBuffer{header, capacity};
}

ShmRingBuffer ShmRingBuffer::attach(int fd)
{
    const auto capacity = validatedCapacity(fd, readIdentity(fd));
    return ShmRingBuffer{mapRegion(fd, requiredBytes(capacity)), capacity};
}

ShmRingBuffer::ShmRingBuffer(RingHeader* mapped, std::size_t slots) noexcept : header(mapped), slotCount(slots) {}

ShmRingBuffer::ShmRingBuffer(ShmRingBuffer&& other) noexcept
    : header(std::exchange(other.header, nullptr)), slotCount(std::exchange(other.slotCount, 0))
{
}

ShmRingBuffer& ShmRingBuffer::operator=(ShmRingBuffer&& other) noexcept
{
    if (this != &other) {
        unmap();
        header = std::exchange(other.header, nullptr);
        slotCount = std::exchange(other.slotCount, 0);
    }
    return *this;
}

ShmRingBuffer::~ShmRingBuffer()
{
    unmap();
}

void ShmRingBuffer::unmap() noexcept
{
    if (header != nullptr) {
        munmap(header, mappedBytes(slotCount));
    }
}

StreamSample* ShmRingBuffer::slotAt(std::uint64_t index) const noexcept
{
    auto* slots = reinterpret_cast<StreamSample*>(header + 1);
    return slots + index % slotCount;
}

std::size_t ShmRingBuffer::capacity() const noexcept
{
    return slotCount;
}

bool ShmRingBuffer::push(const StreamSample& sample) noexcept
{
    const auto head = header->head.load(std::memory_order_relaxed);
    const auto tail = header->tail.load(std::memory_order_acquire);
    if (head - tail >= slotCount) {
        header->dropped.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    *slotAt(head) = sample;
    header->head.store(head + 1, std::memory_order_release);
    return true;
}

std::optional<StreamSample> ShmRingBuffer::pop() noexcept
{
    const auto tail = header->tail.load(std::memory_order_relaxed);
    const auto head = header->head.load(std::memory_order_acquire);
    if (tail == head) {
        return std::nullopt;
    }
    const StreamSample sample = *slotAt(tail);
    header->tail.store(tail + 1, std::memory_order_release);
    return sample;
}

std::uint64_t ShmRingBuffer::droppedCount() const noexcept
{
    return header->dropped.load(std::memory_order_relaxed);
}

void ShmRingBuffer::publishStatus(const RunStatus& status) noexcept
{
    header->percentRealTime.store(status.percentRealTime, std::memory_order_release);
    header->state.store(static_cast<std::uint32_t>(status.state), std::memory_order_release);
}

std::optional<RunStatus> ShmRingBuffer::readStatus() const noexcept
{
    const RunStatus status{header->percentRealTime.load(std::memory_order_acquire),
                           static_cast<RunState>(header->state.load(std::memory_order_acquire)), 0U};
    if (!isValid(status)) {
        return std::nullopt;
    }
    return status;
}

}
