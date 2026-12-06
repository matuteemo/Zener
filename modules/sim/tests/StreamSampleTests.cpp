#include <zener/sim/ipc/StreamSample.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace {

using zener::sim::ipc::isValid;
using zener::sim::ipc::RunState;
using zener::sim::ipc::RunStatus;
using zener::sim::ipc::StreamSample;

static_assert(sizeof(StreamSample) == 24);
static_assert(alignof(StreamSample) == 8);
static_assert(offsetof(StreamSample, simTimeSeconds) == 0);
static_assert(offsetof(StreamSample, channelId) == 8);
static_assert(offsetof(StreamSample, reserved) == 12);
static_assert(offsetof(StreamSample, value) == 16);
static_assert(sizeof(StreamSample) == sizeof(double) + sizeof(std::uint32_t) + sizeof(std::uint32_t) + sizeof(double));
static_assert(std::is_trivially_copyable_v<StreamSample>);
static_assert(std::is_standard_layout_v<StreamSample>);
static_assert(std::is_same_v<decltype(StreamSample::simTimeSeconds), double>);
static_assert(std::is_same_v<decltype(StreamSample::value), double>);
static_assert(std::is_same_v<decltype(StreamSample::channelId), std::uint32_t>);

static_assert(sizeof(RunStatus) == 16);
static_assert(alignof(RunStatus) == 8);
static_assert(offsetof(RunStatus, percentRealTime) == 0);
static_assert(offsetof(RunStatus, state) == 8);
static_assert(offsetof(RunStatus, reserved) == 12);
static_assert(sizeof(RunStatus) == sizeof(double) + sizeof(RunState) + sizeof(std::uint32_t));
static_assert(std::is_trivially_copyable_v<RunStatus>);
static_assert(std::is_standard_layout_v<RunStatus>);
static_assert(std::is_same_v<decltype(RunStatus::percentRealTime), double>);
static_assert(std::is_same_v<std::underlying_type_t<RunState>, std::uint32_t>);
static_assert(static_cast<std::uint32_t>(RunState::Idle) == 0);
static_assert(static_cast<std::uint32_t>(RunState::Running) == 1);
static_assert(static_cast<std::uint32_t>(RunState::Paused) == 2);
static_assert(static_cast<std::uint32_t>(RunState::Error) == 3);

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();

TEST(StreamSampleTests, DefaultSampleIsZeroed)
{
    const StreamSample sample;

    EXPECT_EQ(sample.simTimeSeconds, 0.0);
    EXPECT_EQ(sample.channelId, 0U);
    EXPECT_EQ(sample.reserved, 0U);
    EXPECT_EQ(sample.value, 0.0);
}

TEST(StreamSampleTests, DefaultStatusIsIdleAndZeroed)
{
    const RunStatus status;

    EXPECT_EQ(status.percentRealTime, 0.0);
    EXPECT_EQ(status.state, RunState::Idle);
    EXPECT_EQ(status.reserved, 0U);
}

TEST(StreamSampleTests, FiniteSampleIsValid)
{
    const StreamSample sample{1.5e-3, 7U, 0U, -4.25};

    EXPECT_TRUE(isValid(sample));
}

TEST(StreamSampleTests, NonFiniteTimestampIsRejected)
{
    for (const double bad : {kNaN, kInf, -kInf}) {
        StreamSample sample;
        sample.simTimeSeconds = bad;
        EXPECT_FALSE(isValid(sample));
    }
}

TEST(StreamSampleTests, NonFiniteValueIsRejected)
{
    for (const double bad : {kNaN, kInf, -kInf}) {
        StreamSample sample;
        sample.value = bad;
        EXPECT_FALSE(isValid(sample));
    }
}

TEST(StreamSampleTests, ReservedFieldIsNotValidated)
{
    StreamSample sample;
    sample.reserved = 0xDEADBEEFU;

    EXPECT_TRUE(isValid(sample));
}

TEST(StreamSampleTests, EveryRunStateWithFinitePercentIsValid)
{
    for (const RunState state : {RunState::Idle, RunState::Running, RunState::Paused, RunState::Error}) {
        RunStatus status;
        status.percentRealTime = 100.0;
        status.state = state;
        EXPECT_TRUE(isValid(status));
    }
}

TEST(StreamSampleTests, ZeroAndLargePercentAreValid)
{
    RunStatus status;
    EXPECT_TRUE(isValid(status));

    status.percentRealTime = 3500.0;
    EXPECT_TRUE(isValid(status));
}

TEST(StreamSampleTests, NonFinitePercentIsRejected)
{
    for (const double bad : {kNaN, kInf, -kInf}) {
        RunStatus status;
        status.percentRealTime = bad;
        EXPECT_FALSE(isValid(status));
    }
}

TEST(StreamSampleTests, NegativePercentIsRejected)
{
    RunStatus status;
    status.percentRealTime = -0.1;

    EXPECT_FALSE(isValid(status));
}

TEST(StreamSampleTests, OutOfRangeStateIsRejected)
{
    for (const std::uint32_t raw : {4U, 99U, 0xFFFFFFFFU}) {
        RunStatus status;
        status.state = static_cast<RunState>(raw);
        EXPECT_FALSE(isValid(status));
    }
}

TEST(StreamSampleTests, StatusReservedFieldIsNotValidated)
{
    RunStatus status;
    status.reserved = 0xDEADBEEFU;

    EXPECT_TRUE(isValid(status));
}

}
