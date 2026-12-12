#include "WorkerProcess.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

using zener::sim_worker::test::Csv;
using zener::sim_worker::test::parseCsv;
using zener::sim_worker::test::readFile;
using zener::sim_worker::test::sampleAt;
using zener::sim_worker::test::WorkerRun;

constexpr double stopSeconds = 25e-3;
constexpr double leakageAmps = 1e-6;

struct InputChange {
    std::string source;
    double timeSeconds;
    double value;
};

std::string toJson(const std::vector<InputChange>& changes)
{
    std::string json = "[";
    for (const auto& change : changes) {
        json += std::format("{}{{\"source\":\"{}\",\"time\":{},\"value\":{}}}", json.size() > 1 ? "," : "",
                            change.source, change.timeSeconds, change.value);
    }
    return json + "]";
}

std::vector<InputChange> stressSchedule()
{
    std::vector<InputChange> changes;
    for (int toggle = 1; toggle <= 20; ++toggle) {
        changes.push_back({"VSW", toggle * 1e-3, toggle % 2 == 1 ? 1.0 : 0.0});
    }
    for (int step = 0; step <= 84; ++step) {
        const int phase = step % 8;
        changes.push_back({"IPOT", step * 250e-6, (phase <= 4 ? phase : 8 - phase) * 0.25});
    }
    return changes;
}

std::vector<InputChange> holdSchedule()
{
    return {{"VSW", 0.0, 0.0},  {"IPOT", 0.0, 1.0},   {"VSW", 5e-3, 1.0},
            {"IPOT", 5e-3, 0.0}, {"IPOT", 10e-3, 0.5}, {"IPOT", 15e-3, 1.0}};
}

class InteractiveExternalSourceTests : public zener::sim_worker::test::WorkerProcessTest {
protected:
    static fs::path circuit()
    {
        return fs::path(ZENER_REFERENCE_CIRCUITS_DIR) / "switched_led_potentiometer.cir";
    }

    fs::path schedule() const { return directory / "inputs.json"; }

    fs::path writeSchedule(const std::string& content) const
    {
        std::ofstream(schedule()) << content;
        return schedule();
    }

    WorkerRun simulateWithInputs(const fs::path& inputs) const
    {
        return launch({"--netlist", circuit().string(), "--output", output().string(), "--inputs", inputs.string()});
    }

    Csv simulateSuccessfully(const std::vector<InputChange>& changes) const
    {
        const WorkerRun run = simulateWithInputs(writeSchedule(toJson(changes)));

        EXPECT_TRUE(run.exited);
        EXPECT_EQ(run.exitCode, 0) << run.errors;
        EXPECT_EQ(run.errors, "");
        return parseCsv(readFile(output()));
    }
};

TEST_F(InteractiveExternalSourceTests, StressTogglesAndSweepsRunToTheEnd)
{
    const std::vector<InputChange> changes = stressSchedule();

    const Csv waveforms = simulateSuccessfully(changes);

    ASSERT_FALSE(waveforms.rows.empty());
    EXPECT_NEAR(waveforms.at(waveforms.rows.size() - 1, "time"), stopSeconds, 1e-12);
}

TEST_F(InteractiveExternalSourceTests, OpenSwitchBlocksTheLed)
{
    const double endOfOpenHoldSeconds = 4.95e-3;

    const Csv waveforms = simulateSuccessfully(holdSchedule());

    EXPECT_LE(std::abs(sampleAt(waveforms, "vled#branch", endOfOpenHoldSeconds)), leakageAmps);
}

TEST_F(InteractiveExternalSourceTests, WiperAtGroundBlocksTheLed)
{
    const double endOfGroundHoldSeconds = 9.95e-3;

    const Csv waveforms = simulateSuccessfully(holdSchedule());

    EXPECT_LE(std::abs(sampleAt(waveforms, "vled#branch", endOfGroundHoldSeconds)), leakageAmps);
}

TEST_F(InteractiveExternalSourceTests, OutputNeverOverwritesTheSchedule)
{
    const std::string content = toJson(holdSchedule());
    const fs::path inputs = writeSchedule(content);

    const WorkerRun run =
        launch({"--netlist", circuit().string(), "--output", inputs.string(), "--inputs", inputs.string()});

    EXPECT_TRUE(run.exited);
    EXPECT_EQ(run.exitCode, 1) << run.errors;
    EXPECT_EQ(readFile(inputs), content);
}

struct HoldSample {
    std::string name;
    double timeSeconds;
    double ledAmps;
    double wiperVolts;
};

void PrintTo(const HoldSample& sample, std::ostream* stream)
{
    *stream << sample.name;
}

class InteractiveExternalSourceHoldTests : public InteractiveExternalSourceTests,
                                           public ::testing::WithParamInterface<HoldSample> {};

TEST_P(InteractiveExternalSourceHoldTests, ClosedSwitchMatchesTheWiperPosition)
{
    const HoldSample expected = GetParam();

    const Csv waveforms = simulateSuccessfully(holdSchedule());

    EXPECT_NEAR(sampleAt(waveforms, "vled#branch", expected.timeSeconds), expected.ledAmps, 0.01 * expected.ledAmps);
    EXPECT_NEAR(sampleAt(waveforms, "wiper", expected.timeSeconds), expected.wiperVolts, 0.01 * expected.wiperVolts);
}

INSTANTIATE_TEST_SUITE_P(InteractiveExternalSourceTests, InteractiveExternalSourceHoldTests,
                         ::testing::Values(HoldSample{"WiperAtMiddle", 14.95e-3, 1.001e-3, 2.247},
                                           HoldSample{"WiperAtTop", 19.95e-3, 12.65e-3, 4.965}),
                         [](const auto& testInfo) { return testInfo.param.name; });

struct InvalidSchedule {
    std::string name;
    std::optional<std::string> content;
};

void PrintTo(const InvalidSchedule& schedule, std::ostream* stream)
{
    *stream << schedule.name;
}

class InteractiveExternalSourceInvalidScheduleTests : public InteractiveExternalSourceTests,
                                                      public ::testing::WithParamInterface<InvalidSchedule> {};

TEST_P(InteractiveExternalSourceInvalidScheduleTests, InvalidScheduleFailsWithoutOutput)
{
    const InvalidSchedule invalid = GetParam();
    const fs::path inputs = invalid.content ? writeSchedule(*invalid.content) : directory / "absent.json";

    const WorkerRun run = simulateWithInputs(inputs);

    EXPECT_TRUE(run.exited) << "the worker crashed";
    EXPECT_EQ(run.exitCode, 1) << run.errors;
    EXPECT_NE(run.errors.find("invalid input schedule"), std::string::npos) << run.errors;
    EXPECT_FALSE(fs::exists(output()));
}

INSTANTIATE_TEST_SUITE_P(
    InteractiveExternalSourceTests, InteractiveExternalSourceInvalidScheduleTests,
    ::testing::Values(
        InvalidSchedule{"MissingFile", std::nullopt},
        InvalidSchedule{"MalformedJson", R"([{"source":"VSW",)"},
        InvalidSchedule{"NotAnArray", R"({"source":"VSW","time":0,"value":1})"},
        InvalidSchedule{"EntryNotAnObject", R"([1])"},
        InvalidSchedule{"MissingValue", R"([{"source":"VSW","time":0}])"},
        InvalidSchedule{"SourceNotAString", R"([{"source":1,"time":0,"value":1}])"},
        InvalidSchedule{"TimeNotANumber", R"([{"source":"VSW","time":"0","value":1}])"},
        InvalidSchedule{"EmptySource", R"([{"source":"","time":0,"value":1}])"},
        InvalidSchedule{"NegativeTime", R"([{"source":"VSW","time":-1e-3,"value":1}])"},
        InvalidSchedule{"OverflowingValue", R"([{"source":"VSW","time":0,"value":1e999}])"},
        InvalidSchedule{"ChangesTooClose",
                        R"([{"source":"VSW","time":1e-3,"value":1},{"source":"VSW","time":1.019e-3,"value":0}])"},
        InvalidSchedule{"ChangesTooCloseAfterLowercasing",
                        R"([{"source":"VSW","time":1e-3,"value":1},{"source":"vsw","time":1.019e-3,"value":0}])"},
        InvalidSchedule{"SourceNotExternal", R"([{"source":"VSUP","time":1e-3,"value":1}])"}),
    [](const auto& testInfo) { return testInfo.param.name; });

}
