#include <gtest/gtest.h>

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

std::string readFile(const fs::path& path)
{
    std::ifstream stream(path);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

std::vector<std::string> split(const std::string& text, char separator)
{
    std::vector<std::string> parts;
    std::istringstream stream(text);
    for (std::string part; std::getline(stream, part, separator);) {
        parts.push_back(part);
    }
    return parts;
}

struct Csv {
    std::vector<std::string> header;
    std::vector<std::vector<double>> rows;

    double at(std::size_t row, const std::string& name) const
    {
        for (std::size_t column = 0; column < header.size(); ++column) {
            if (header[column] == name) {
                return rows.at(row).at(column);
            }
        }
        ADD_FAILURE() << "missing column " << name;
        return 0.0;
    }
};

Csv parseCsv(const std::string& text)
{
    Csv csv;
    for (const auto& line : split(text, '\n')) {
        if (csv.header.empty()) {
            csv.header = split(line, ',');
            continue;
        }
        std::vector<double> row;
        for (const auto& cell : split(line, ',')) {
            row.push_back(std::stod(cell));
        }
        csv.rows.push_back(row);
    }
    return csv;
}

struct WorkerRun {
    bool exited{false};
    int exitCode{-1};
    std::string errors;
};

class WorkerDcDividerTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::string pattern = (fs::temp_directory_path() / "zener-worker-test-XXXXXX").string();
        ASSERT_NE(mkdtemp(pattern.data()), nullptr);
        directory = pattern;
    }

    void TearDown() override { fs::remove_all(directory); }

    fs::path writeNetlist(const std::string& body) const
    {
        const fs::path path = directory / "circuit.cir";
        std::ofstream(path) << body;
        return path;
    }

    fs::path output() const { return directory / "result.csv"; }

    WorkerRun launch(std::vector<std::string> arguments) const
    {
        arguments.insert(arguments.begin(), ZENER_SPICE_WORKER_PATH);
        std::vector<char*> argv;
        for (auto& argument : arguments) {
            argv.push_back(argument.data());
        }
        argv.push_back(nullptr);

        const fs::path errorLog = directory / "stderr.txt";
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, errorLog.c_str(),
                                         O_WRONLY | O_CREAT | O_TRUNC, 0600);
        posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());

        WorkerRun run;
        pid_t child = 0;
        const int spawned = posix_spawn(&child, argv.front(), &actions, nullptr, argv.data(), environ);
        posix_spawn_file_actions_destroy(&actions);
        if (spawned != 0) {
            ADD_FAILURE() << "cannot spawn " << argv.front();
            return run;
        }
        int status = 0;
        waitpid(child, &status, 0);
        run.exited = WIFEXITED(status);
        run.exitCode = run.exited ? WEXITSTATUS(status) : -1;
        run.errors = readFile(errorLog);
        return run;
    }

    WorkerRun simulate(const fs::path& netlist) const
    {
        return launch({"--netlist", netlist.string(), "--output", output().string()});
    }

    Csv simulateSuccessfully(const std::string& netlist) const
    {
        const WorkerRun run = simulate(writeNetlist(netlist));
        EXPECT_TRUE(run.exited);
        EXPECT_EQ(run.exitCode, 0) << run.errors;
        return parseCsv(readFile(output()));
    }

    void expectCleanFailure(const std::string& netlist, const std::string& diagnostic) const
    {
        const WorkerRun run = simulate(writeNetlist(netlist));
        EXPECT_TRUE(run.exited) << "the worker crashed";
        EXPECT_NE(run.exitCode, 0);
        EXPECT_NE(run.errors.find(diagnostic), std::string::npos) << run.errors;
        EXPECT_FALSE(fs::exists(output()));
    }

    fs::path directory;
};

const std::string divider = "divider\nV1 in 0 DC 10\nR1 in out 1k\nR2 out 0 1k\n";

TEST_F(WorkerDcDividerTests, ReferenceDividerGivesHalfOfTheInput)
{
    const WorkerRun run = simulate(fs::path(ZENER_REFERENCE_CIRCUITS_DIR) / "dc_voltage_divider.cir");

    ASSERT_TRUE(run.exited);
    ASSERT_EQ(run.exitCode, 0) << run.errors;
    EXPECT_EQ(run.errors, "");
    const Csv csv = parseCsv(readFile(output()));
    ASSERT_FALSE(csv.header.empty());
    EXPECT_EQ(csv.header.front(), "time");
    ASSERT_EQ(csv.rows.size(), 1u);
    EXPECT_EQ(csv.at(0, "time"), 0.0);
    EXPECT_NEAR(csv.at(0, "out"), 5.0, 1e-6);
    EXPECT_NEAR(csv.at(0, "in"), 10.0, 1e-6);
    EXPECT_NEAR(csv.at(0, "v1#branch"), -0.005, 1e-9);
}

TEST_F(WorkerDcDividerTests, TransientPutsTimeFirstAndOnlyOnce)
{
    const Csv csv = simulateSuccessfully(divider + ".tran 1u 10u\n.end\n");

    ASSERT_FALSE(csv.header.empty());
    EXPECT_EQ(csv.header.front(), "time");
    std::size_t timeColumns = 0;
    for (const auto& name : csv.header) {
        timeColumns += name == "time" ? 1u : 0u;
    }
    EXPECT_EQ(timeColumns, 1u);
    ASSERT_GT(csv.rows.size(), 1u);
    EXPECT_NEAR(csv.at(csv.rows.size() - 1, "time"), 10e-6, 1e-12);
    EXPECT_NEAR(csv.at(csv.rows.size() - 1, "out"), 5.0, 1e-6);
}

TEST_F(WorkerDcDividerTests, SubcircuitNodesAreExported)
{
    const Csv csv = simulateSuccessfully(
        "subcircuit\n.subckt half top mid\nR1 top inner 500\nR2 inner mid 500\n.ends\n"
        "V1 in 0 DC 10\nX1 in out half\nR3 out 0 1k\n.op\n.end\n");

    ASSERT_EQ(csv.rows.size(), 1u);
    EXPECT_NEAR(csv.at(0, "x1.inner"), 7.5, 1e-6);
}

TEST_F(WorkerDcDividerTests, BenignWarningsAreForwardedAndSucceed)
{
    const WorkerRun run = simulate(writeNetlist(divider + "C1 a b 1u\nR3 a b 1k\n.op\n.end\n"));

    ASSERT_TRUE(run.exited);
    EXPECT_EQ(run.exitCode, 0) << run.errors;
    EXPECT_NE(run.errors.find("Warning"), std::string::npos) << run.errors;
    EXPECT_NEAR(parseCsv(readFile(output())).at(0, "out"), 5.0, 1e-6);
}

TEST_F(WorkerDcDividerTests, UnknownSubcircuitFails)
{
    expectCleanFailure("bad\nV1 in 0 DC 1\nX1 in 0 nosuchsubckt\n.op\n.end\n", "rror");
}

TEST_F(WorkerDcDividerTests, DroppedElementFails)
{
    expectCleanFailure("bad\nV1 in 0 DC 10\nR1 in out\nR2 out 0 1k\n.op\n.end\n", "ignored!");
}

TEST_F(WorkerDcDividerTests, UnsolvableCircuitFails)
{
    expectCleanFailure("bad\nV1 in 0 DC 1\nV2 in 0 DC 2\n.op\n.end\n", "rror");
}

TEST_F(WorkerDcDividerTests, MissingIncludeFails)
{
    expectCleanFailure(divider + ".include does_not_exist.lib\n.op\n.end\n", "does_not_exist.lib");
}

TEST_F(WorkerDcDividerTests, QuitInsideTheNetlistFails)
{
    expectCleanFailure(divider + ".control\nquit 0\n.endc\n.op\n.end\n", "ngspice requested exit");
}

TEST_F(WorkerDcDividerTests, NetlistWithoutAnalysisFails)
{
    expectCleanFailure(divider + ".end\n", "zener-spice-worker:");
}

TEST_F(WorkerDcDividerTests, EmptyNetlistFails)
{
    expectCleanFailure("", "zener-spice-worker:");
}

TEST_F(WorkerDcDividerTests, TwoAnalysesFail)
{
    expectCleanFailure(divider + ".op\n.tran 1u 10u\n.end\n", "exactly one analysis");
}

TEST_F(WorkerDcDividerTests, UnsupportedAnalysisFails)
{
    expectCleanFailure(divider + ".dc V1 0 10 1\n.end\n", "unsupported analysis");
}

TEST_F(WorkerDcDividerTests, MissingNetlistFileFails)
{
    const WorkerRun run = simulate(directory / "absent.cir");

    EXPECT_TRUE(run.exited);
    EXPECT_NE(run.exitCode, 0);
    EXPECT_NE(run.errors.find("absent.cir"), std::string::npos) << run.errors;
}

TEST_F(WorkerDcDividerTests, MissingArgumentsPrintUsage)
{
    const WorkerRun run = launch({"--netlist"});

    EXPECT_TRUE(run.exited);
    EXPECT_NE(run.exitCode, 0);
    EXPECT_NE(run.errors.find("usage:"), std::string::npos) << run.errors;
}

TEST_F(WorkerDcDividerTests, OutputNeverOverwritesTheNetlist)
{
    const std::string content = divider + ".op\n.end\n";
    const fs::path netlist = writeNetlist(content);

    const WorkerRun run = launch({"--netlist", netlist.string(), "--output", netlist.string()});

    EXPECT_TRUE(run.exited);
    EXPECT_NE(run.exitCode, 0);
    EXPECT_EQ(readFile(netlist), content);
}

TEST_F(WorkerDcDividerTests, InitFileInTheWorkingDirectoryIsNotExecuted)
{
    std::ofstream(directory / ".spiceinit") << "quit 3\n";
    writeNetlist(divider + ".op\n.end\n");

    const WorkerRun run = launch({"--netlist", "circuit.cir", "--output", "result.csv"});

    ASSERT_TRUE(run.exited);
    EXPECT_EQ(run.exitCode, 0) << run.errors;
    EXPECT_NEAR(parseCsv(readFile(output())).at(0, "out"), 5.0, 1e-6);
}

}
