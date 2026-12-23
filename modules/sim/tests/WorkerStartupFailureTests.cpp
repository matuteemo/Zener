#include "EnvironmentOverride.hpp"
#include "LiveRun.hpp"
#include "WorkerProcess.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

using namespace std::chrono_literals;

using zener::sim::SimClient;
using zener::sim::ipc::RunState;
using zener::sim::test::awaitState;
using zener::sim::test::EnvironmentOverride;
using zener::sim::test::referenceNetlist;
using zener::sim_worker::test::WorkerRun;

const std::string directoryWithoutFileCreation = "/proc";
const std::string directoryFailure = "cannot create an isolated directory";

std::vector<std::string> smallNetlist()
{
    return referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u");
}

std::vector<std::string> netlistLargerThanTheSocketBuffer()
{
    return referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u",
                            std::vector<std::string>(20000, "* " + std::string(100, 'x')));
}

class WorkerStartupFailureTests : public zener::sim_worker::test::WorkerProcessTest {
protected:
    EnvironmentOverride initializeNgspiceWith(const std::string& script) const
    {
        std::ofstream(directory / "spinit") << script << '\n';
        return {"SPICE_SCRIPTS", directory.string()};
    }
};

TEST_F(WorkerStartupFailureTests, DirectoryFailureReachesTheClient)
{
    const EnvironmentOverride temporary("TMPDIR", directoryWithoutFileCreation);

    SimClient client(ZENER_SPICE_WORKER_PATH, smallNetlist());

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_NE(client.lastError().find(directoryFailure), std::string::npos) << client.lastError();
}

TEST_F(WorkerStartupFailureTests, DirectoryFailureReachesTheClientOfALargeNetlist)
{
    const EnvironmentOverride temporary("TMPDIR", directoryWithoutFileCreation);

    SimClient client(ZENER_SPICE_WORKER_PATH, netlistLargerThanTheSocketBuffer());

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_NE(client.lastError().find(directoryFailure), std::string::npos) << client.lastError();
}

TEST_F(WorkerStartupFailureTests, NgspiceExitReachesTheClientWithItsStatus)
{
    const EnvironmentOverride scripts = initializeNgspiceWith("quit 3");

    SimClient client(ZENER_SPICE_WORKER_PATH, smallNetlist());

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_NE(client.lastError().find("exit with status 3"), std::string::npos) << client.lastError();
}

TEST_F(WorkerStartupFailureTests, NgspiceFatalLineReachesTheClient)
{
    const EnvironmentOverride scripts = initializeNgspiceWith("source /missing.cir");

    SimClient client(ZENER_SPICE_WORKER_PATH, smallNetlist());

    EXPECT_TRUE(awaitState(client, RunState::Error));
    EXPECT_NE(client.lastError().find("cannot recover"), std::string::npos) << client.lastError();
}

TEST_F(WorkerStartupFailureTests, ImmediateStopDoesNotHideTheFailure)
{
    const EnvironmentOverride scripts = initializeNgspiceWith("quit 3");
    SimClient client(ZENER_SPICE_WORKER_PATH, smallNetlist());

    client.stop(5s);

    EXPECT_EQ(client.state(), RunState::Error);
    EXPECT_NE(client.lastError().find("exit with status 3"), std::string::npos) << client.lastError();
}

TEST_F(WorkerStartupFailureTests, NgspiceExitLeavesNoDirectoryBehind)
{
    const EnvironmentOverride scripts = initializeNgspiceWith("quit 3");
    const fs::path temporaryDirectory = directory / "temporary";
    fs::create_directory(temporaryDirectory);
    const EnvironmentOverride temporary("TMPDIR", temporaryDirectory.string());
    SimClient client(ZENER_SPICE_WORKER_PATH, smallNetlist());

    const bool failed = awaitState(client, RunState::Error);

    EXPECT_TRUE(failed);
    EXPECT_TRUE(fs::is_empty(temporaryDirectory));
}

TEST_F(WorkerStartupFailureTests, BatchRunFailsWithoutCrashing)
{
    const EnvironmentOverride scripts = initializeNgspiceWith("quit 3");

    const WorkerRun run = simulate(fs::path(ZENER_REFERENCE_CIRCUITS_DIR) / "dc_voltage_divider.cir");

    EXPECT_TRUE(run.exited);
    EXPECT_EQ(run.exitCode, 1);
    EXPECT_NE(run.errors.find("exit with status 3"), std::string::npos) << run.errors;
    EXPECT_FALSE(fs::exists(output()));
}

}
