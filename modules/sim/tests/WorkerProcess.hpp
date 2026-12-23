#pragma once

#include <gtest/gtest.h>

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace zener::sim_worker::test {

namespace fs = std::filesystem;

inline std::string readFile(const fs::path& path)
{
    std::ifstream stream(path);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

inline std::vector<std::string> split(const std::string& text, char separator)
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

    std::optional<std::size_t> columnIndex(const std::string& name) const
    {
        const auto found = std::ranges::find(header, name);
        if (found == header.end()) {
            ADD_FAILURE() << "missing column " << name;
            return std::nullopt;
        }
        return static_cast<std::size_t>(found - header.begin());
    }

    double at(std::size_t row, const std::string& name) const
    {
        const auto index = columnIndex(name);
        return index ? rows.at(row).at(*index) : 0.0;
    }

    std::vector<double> column(const std::string& name) const
    {
        std::vector<double> values;
        if (const auto index = columnIndex(name)) {
            for (const auto& row : rows) {
                values.push_back(row.at(*index));
            }
        }
        return values;
    }
};

inline Csv parseCsv(const std::string& text)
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

inline double sampleAt(const Csv& csv, const std::string& name, double time)
{
    const std::vector<double> times = csv.column("time");
    const std::vector<double> values = csv.column(name);
    if (times.empty() || values.size() != times.size() || time < times.front() || time > times.back()) {
        ADD_FAILURE() << "cannot sample " << name << " at " << time;
        return NAN;
    }
    const auto right = static_cast<std::size_t>(std::ranges::lower_bound(times, time) - times.begin());
    if (times[right] == time) {
        return values[right];
    }
    const std::size_t left = right - 1;
    const double fraction = (time - times[left]) / (times[right] - times[left]);
    return values[left] + fraction * (values[right] - values[left]);
}

struct WorkerRun {
    bool exited{false};
    int exitCode{-1};
    std::string errors;
};

class WorkerProcessTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::string pattern = (fs::temp_directory_path() / "zener-worker-test-XXXXXX").string();
        ASSERT_NE(mkdtemp(pattern.data()), nullptr);
        directory = pattern;
    }

    void TearDown() override { fs::remove_all(directory); }

    fs::path output() const { return directory / "result.csv"; }

    WorkerRun launch(std::vector<std::string> arguments) const
    {
        arguments.insert(arguments.begin(), ZENER_SPICE_WORKER_PATH);
        std::vector<char*> argv;
        for (auto& argument : arguments) {
            argv.push_back(argument.data());
        }
        argv.push_back(nullptr);

        std::vector<std::string> variables = environment;
        std::vector<char*> envp;
        for (auto& variable : variables) {
            envp.push_back(variable.data());
        }
        for (char** inherited = environ; *inherited != nullptr; ++inherited) {
            envp.push_back(*inherited);
        }
        envp.push_back(nullptr);

        const fs::path errorLog = directory / "stderr.txt";
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, errorLog.c_str(),
                                         O_WRONLY | O_CREAT | O_TRUNC, 0600);
        posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());

        WorkerRun run;
        pid_t child = 0;
        const int spawned = posix_spawn(&child, argv.front(), &actions, nullptr, argv.data(), envp.data());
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

    fs::path directory;
    std::vector<std::string> environment;
};

}
