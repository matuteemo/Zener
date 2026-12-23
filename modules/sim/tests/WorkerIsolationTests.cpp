#include "LiveRun.hpp"
#include "WorkerProcess.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

namespace fs = std::filesystem;

using zener::sim::SimClient;
using zener::sim::test::awaitSamples;
using zener::sim::test::referenceNetlist;
using zener::sim_worker::test::parseCsv;
using zener::sim_worker::test::readFile;
using zener::sim_worker::test::WorkerRun;

class WorkerIsolationTests : public zener::sim_worker::test::WorkerProcessTest {};

TEST_F(WorkerIsolationTests, InitFileInTheHomeDirectoryIsNotExecuted)
{
    const fs::path home = directory / "home";
    fs::create_directory(home);
    std::ofstream(home / ".spiceinit") << "quit 3\n";
    environment = {"LD_PRELOAD=" ZENER_PASSWORD_HOME_OVERRIDE_PATH, "ZENER_TEST_PASSWORD_HOME=" + home.string(),
                   "ASAN_OPTIONS=verify_asan_link_order=0"};

    const WorkerRun run = simulate(fs::path(ZENER_REFERENCE_CIRCUITS_DIR) / "dc_voltage_divider.cir");

    ASSERT_TRUE(run.exited);
    ASSERT_EQ(run.exitCode, 0) << run.errors;
    EXPECT_NEAR(parseCsv(readFile(output())).at(0, "out"), 5.0, 1e-6);
}

TEST(LiveWorkerIsolationTests, TemporaryDirectoryIsGoneAfterTheFirstSample)
{
    SimClient client(ZENER_SPICE_WORKER_PATH,
                     referenceNetlist("inverting_opamp_stage.cir", ".tran 20u 100 0 20u"));
    ASSERT_TRUE(awaitSamples(client)) << client.lastError();

    const std::string workingDirectory =
        fs::read_symlink("/proc/" + std::to_string(client.workerPid()) + "/cwd").string();

    EXPECT_TRUE(workingDirectory.ends_with(" (deleted)")) << workingDirectory;
}

}
