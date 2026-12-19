#include <zener/sim/ipc/ShmRingBuffer.hpp>

#include <gtest/gtest.h>

#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <limits>
#include <optional>
#include <thread>
#include <vector>

namespace {

using zener::sim::ipc::InvalidRing;
using zener::sim::ipc::ProtocolMismatch;
using zener::sim::ipc::protocolVersion;
using zener::sim::ipc::RingIdentity;
using zener::sim::ipc::ringMagic;
using zener::sim::ipc::RunState;
using zener::sim::ipc::RunStatus;
using zener::sim::ipc::ShmRingBuffer;
using zener::sim::ipc::StreamSample;

constexpr std::uint32_t channelCount = 7;

class MemoryFile {
public:
    MemoryFile() : descriptor(memfd_create("zener-ring-test", MFD_CLOEXEC)) {}

    MemoryFile(const MemoryFile&) = delete;
    MemoryFile& operator=(const MemoryFile&) = delete;

    ~MemoryFile()
    {
        if (descriptor >= 0) {
            close(descriptor);
        }
    }

    int fd() const { return descriptor; }

private:
    int descriptor;
};

StreamSample sampleAt(std::uint64_t index)
{
    return {static_cast<double>(index), static_cast<std::uint32_t>(index % channelCount), 0U,
            -static_cast<double>(index)};
}

bool isIntact(const StreamSample& sample)
{
    const auto index = static_cast<std::uint64_t>(sample.simTimeSeconds);
    return sample.channelId == index % channelCount && sample.value == -sample.simTimeSeconds;
}

std::vector<std::uint64_t> drainIndices(ShmRingBuffer& ring)
{
    std::vector<std::uint64_t> indices;
    while (const auto sample = ring.pop()) {
        indices.push_back(static_cast<std::uint64_t>(sample->simTimeSeconds));
    }
    return indices;
}

void overwriteIdentity(int fd, const RingIdentity& identity)
{
    ASSERT_EQ(pwrite(fd, &identity, sizeof(identity), 0), static_cast<ssize_t>(sizeof(identity)));
}

struct ReceivedStream {
    std::uint64_t count{0};
    std::uint64_t torn{0};
    std::uint64_t outOfOrder{0};
    std::optional<std::uint64_t> last;

    void accept(const StreamSample& sample)
    {
        const auto index = static_cast<std::uint64_t>(sample.simTimeSeconds);
        torn += isIntact(sample) ? 0U : 1U;
        outOfOrder += (last && index <= *last) ? 1U : 0U;
        last = index;
        ++count;
    }
};

ReceivedStream streamConcurrently(ShmRingBuffer& ring, std::uint64_t total)
{
    std::atomic<bool> producing{true};
    ReceivedStream stream;
    std::thread producer([&] {
        for (std::uint64_t index = 0; index < total; ++index) {
            ring.push(sampleAt(index));
        }
        producing.store(false);
    });
    while (producing.load()) {
        if (const auto sample = ring.pop()) {
            stream.accept(*sample);
        }
    }
    producer.join();
    while (const auto sample = ring.pop()) {
        stream.accept(*sample);
    }
    return stream;
}

TEST(ShmRingBufferTests, CreateRejectsZeroCapacity)
{
    const MemoryFile file;

    EXPECT_THROW(ShmRingBuffer::create(file.fd(), 0), InvalidRing);
}

TEST(ShmRingBufferTests, CreatedAndAttachedRingsReportTheCapacity)
{
    const MemoryFile file;

    const auto created = ShmRingBuffer::create(file.fd(), 16);
    const auto attached = ShmRingBuffer::attach(file.fd());

    EXPECT_EQ(created.capacity(), 16U);
    EXPECT_EQ(attached.capacity(), 16U);
}

TEST(ShmRingBufferTests, PopOnEmptyRingReturnsNothing)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);

    EXPECT_FALSE(ring.pop().has_value());
}

TEST(ShmRingBufferTests, PushedSamplesPopInFifoOrder)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);

    for (std::uint64_t index = 0; index < 3; ++index) {
        EXPECT_TRUE(ring.push(sampleAt(index)));
    }

    EXPECT_EQ(drainIndices(ring), (std::vector<std::uint64_t>{0, 1, 2}));
}

TEST(ShmRingBufferTests, FifoOrderHoldsAcrossWrapAround)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);
    std::vector<std::uint64_t> received;

    for (std::uint64_t index = 0; index < 15; ++index) {
        EXPECT_TRUE(ring.push(sampleAt(index)));
        if (index % 3 == 2) {
            const auto batch = drainIndices(ring);
            received.insert(received.end(), batch.begin(), batch.end());
        }
    }

    EXPECT_EQ(received, (std::vector<std::uint64_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}));
}

TEST(ShmRingBufferTests, PushOnFullRingDropsTheNewSampleAndCountsIt)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 2);

    EXPECT_TRUE(ring.push(sampleAt(0)));
    EXPECT_TRUE(ring.push(sampleAt(1)));
    EXPECT_FALSE(ring.push(sampleAt(2)));

    EXPECT_EQ(ring.droppedCount(), 1U);
    EXPECT_EQ(drainIndices(ring), (std::vector<std::uint64_t>{0, 1}));
}

TEST(ShmRingBufferTests, DrainedFullRingAcceptsSamplesAgain)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 2);
    ring.push(sampleAt(0));
    ring.push(sampleAt(1));
    ring.push(sampleAt(2));
    drainIndices(ring);

    EXPECT_TRUE(ring.push(sampleAt(3)));

    EXPECT_EQ(drainIndices(ring), (std::vector<std::uint64_t>{3}));
    EXPECT_EQ(ring.droppedCount(), 1U);
}

TEST(ShmRingBufferTests, AttachedProducerFeedsTheCreatorConsumer)
{
    const MemoryFile file;
    auto consumer = ShmRingBuffer::create(file.fd(), 4);
    auto producer = ShmRingBuffer::attach(file.fd());

    producer.push(sampleAt(5));
    const auto sample = consumer.pop();

    ASSERT_TRUE(sample.has_value());
    EXPECT_DOUBLE_EQ(sample->simTimeSeconds, 5.0);
    EXPECT_EQ(sample->channelId, 5U);
    EXPECT_DOUBLE_EQ(sample->value, -5.0);
}

TEST(ShmRingBufferTests, AttachRejectsAProtocolVersionMismatch)
{
    const MemoryFile file;
    const auto ring = ShmRingBuffer::create(file.fd(), 4);

    overwriteIdentity(file.fd(), {ringMagic, protocolVersion + 1U, 4U});

    EXPECT_THROW(ShmRingBuffer::attach(file.fd()), ProtocolMismatch);
}

TEST(ShmRingBufferTests, AttachRejectsAnUnknownMagic)
{
    const MemoryFile file;
    const auto ring = ShmRingBuffer::create(file.fd(), 4);

    overwriteIdentity(file.fd(), {ringMagic + 1U, protocolVersion, 4U});

    EXPECT_THROW(ShmRingBuffer::attach(file.fd()), InvalidRing);
}

TEST(ShmRingBufferTests, AttachRejectsARegionSmallerThanItsCapacity)
{
    const MemoryFile file;
    const auto ring = ShmRingBuffer::create(file.fd(), 4);

    overwriteIdentity(file.fd(), {ringMagic, protocolVersion, 1024U});

    EXPECT_THROW(ShmRingBuffer::attach(file.fd()), InvalidRing);
}

TEST(ShmRingBufferTests, AttachRejectsAnEmptyRegion)
{
    const MemoryFile file;

    EXPECT_THROW(ShmRingBuffer::attach(file.fd()), InvalidRing);
}

TEST(ShmRingBufferTests, ConcurrentProducerAndConsumerExchangeUntornSamplesInOrder)
{
    constexpr std::uint64_t total = 100000;
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 64);

    const auto stream = streamConcurrently(ring, total);

    EXPECT_EQ(stream.torn, 0U);
    EXPECT_EQ(stream.outOfOrder, 0U);
    EXPECT_EQ(stream.count + ring.droppedCount(), total);
}

TEST(ShmRingBufferTests, FreshRingReportsAnIdleStatus)
{
    const MemoryFile file;
    const auto ring = ShmRingBuffer::create(file.fd(), 4);

    const auto status = ring.readStatus();

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->state, RunState::Idle);
    EXPECT_DOUBLE_EQ(status->percentRealTime, 0.0);
}

TEST(ShmRingBufferTests, PublishedStatusIsReadThroughAnotherMapping)
{
    const MemoryFile file;
    const auto reader = ShmRingBuffer::create(file.fd(), 4);
    auto writer = ShmRingBuffer::attach(file.fd());

    writer.publishStatus({42.5, RunState::Running, 0U});
    const auto status = reader.readStatus();

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->state, RunState::Running);
    EXPECT_DOUBLE_EQ(status->percentRealTime, 42.5);
}

TEST(ShmRingBufferTests, StatusWithNonFinitePercentIsRejected)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);

    for (const double bad : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
                             -std::numeric_limits<double>::infinity()}) {
        ring.publishStatus({bad, RunState::Running, 0U});
        EXPECT_FALSE(ring.readStatus().has_value());
    }
}

TEST(ShmRingBufferTests, StatusWithNegativePercentIsRejected)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);

    ring.publishStatus({-0.1, RunState::Running, 0U});

    EXPECT_FALSE(ring.readStatus().has_value());
}

TEST(ShmRingBufferTests, StatusWithOutOfRangeStateIsRejected)
{
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);

    ring.publishStatus({50.0, static_cast<RunState>(4U), 0U});

    EXPECT_FALSE(ring.readStatus().has_value());
}

TEST(ShmRingBufferTests, ConcurrentStatusWriterAndReaderSeeOnlyValidSnapshots)
{
    constexpr int rounds = 50000;
    const MemoryFile file;
    auto ring = ShmRingBuffer::create(file.fd(), 4);
    std::atomic<bool> writing{true};
    int rejected = 0;

    std::thread writer([&] {
        for (int round = 0; round < rounds; ++round) {
            ring.publishStatus(round % 2 == 0 ? RunStatus{25.0, RunState::Running, 0U}
                                              : RunStatus{150.0, RunState::Paused, 0U});
        }
        writing.store(false);
    });
    while (writing.load()) {
        rejected += ring.readStatus().has_value() ? 0 : 1;
    }
    writer.join();

    EXPECT_EQ(rejected, 0);
}

}
