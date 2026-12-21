#include <zener/sim_worker/RunWorker.hpp>

#include "SpiceWorkerEngine.hpp"

#include <array>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <system_error>

namespace zener::sim_worker {

namespace {

namespace fs = std::filesystem;

constexpr int success = 0;
constexpr int failure = 1;
constexpr int usageError = 2;

struct Arguments {
    fs::path netlist;
    fs::path output;
    fs::path inputs;
};

std::optional<Arguments> parseArguments(int argc, char** argv)
{
    Arguments arguments;
    for (int index = 1; index + 1 < argc; index += 2) {
        const std::string_view option{argv[index]};
        if (option == "--netlist") {
            arguments.netlist = argv[index + 1];
        } else if (option == "--output") {
            arguments.output = argv[index + 1];
        } else if (option == "--inputs") {
            arguments.inputs = argv[index + 1];
        }
    }
    const bool hasInputs = !arguments.inputs.empty();
    if (argc != (hasInputs ? 7 : 5) || arguments.netlist.empty() || arguments.output.empty()) {
        return std::nullopt;
    }
    return Arguments{fs::absolute(arguments.netlist), fs::absolute(arguments.output),
                     hasInputs ? fs::absolute(arguments.inputs) : fs::path{}};
}

std::optional<std::vector<std::string>> readLines(const fs::path& path)
{
    std::ifstream stream(path);
    if (!stream) {
        return std::nullopt;
    }
    std::vector<std::string> lines;
    for (std::string line; std::getline(stream, line);) {
        lines.push_back(line);
    }
    return lines;
}

class IsolatedHome {
public:
    IsolatedHome()
    {
        std::string pattern = (fs::temp_directory_path() / "zener-spice-worker-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::system_error(errno, std::generic_category(), "cannot create an isolated directory");
        }
        path = pattern;
        fs::current_path(path);
        if (setenv("HOME", path.c_str(), 1) != 0) {
            throw std::system_error(errno, std::generic_category(), "cannot isolate HOME");
        }
    }

    IsolatedHome(const IsolatedHome&) = delete;
    IsolatedHome& operator=(const IsolatedHome&) = delete;

    ~IsolatedHome() { remove(); }

    void remove() const
    {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }

private:
    fs::path path;
};

void writeNumber(std::ostream& stream, double value)
{
    std::array<char, 32> buffer{};
    const auto written =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::general, 17);
    stream.write(buffer.data(), written.ptr - buffer.data());
}

bool writeCsv(const fs::path& path, const std::vector<SignalVector>& vectors)
{
    std::ofstream stream(path);
    std::string_view separator;
    for (const auto& vector : vectors) {
        stream << separator << vector.name;
        separator = ",";
    }
    stream << '\n';
    for (std::size_t row = 0; row < vectors.front().values.size(); ++row) {
        separator = {};
        for (const auto& vector : vectors) {
            stream << separator;
            writeNumber(stream, vector.values[row]);
            separator = ",";
        }
        stream << '\n';
    }
    stream.flush();
    return stream.good();
}

int fail(const std::string& reason)
{
    std::cerr << "zener-spice-worker: " << reason << '\n';
    return failure;
}

bool overwrites(const fs::path& output, const fs::path& input)
{
    std::error_code notComparable;
    return !input.empty() && fs::equivalent(input, output, notComparable);
}

InputSchedule loadSchedule(const fs::path& path)
{
    return path.empty() ? InputSchedule{} : InputSchedule::load(path);
}

int run(const Arguments& arguments)
{
    if (overwrites(arguments.output, arguments.netlist)) {
        return fail("the output would overwrite the netlist");
    }
    if (overwrites(arguments.output, arguments.inputs)) {
        return fail("the output would overwrite the input schedule");
    }
    auto netlist = readLines(arguments.netlist);
    if (!netlist) {
        return fail("cannot read " + arguments.netlist.string());
    }
    auto schedule = loadSchedule(arguments.inputs);
    const IsolatedHome home;
    const auto result = simulate(std::move(*netlist), std::move(schedule));
    if (!result) {
        return failure;
    }
    if (!writeCsv(arguments.output, *result)) {
        return fail("cannot write " + arguments.output.string());
    }
    return success;
}

std::optional<int> parseDescriptor(std::string_view text)
{
    int descriptor = -1;
    const auto* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, descriptor);
    if (parsed.ec != std::errc{} || parsed.ptr != end || descriptor < 0) {
        return std::nullopt;
    }
    return descriptor;
}

int runLive(int sharedMemory, int control)
{
    const IsolatedHome home;
    LiveSession live(sim::ipc::ShmRingBuffer::attach(sharedMemory), sim::ipc::ControlChannel{control},
                     [&home](int exitCode) {
                         home.remove();
                         std::_Exit(exitCode);
                     });
    simulateLive(live.start(), live);
}

int printUsage()
{
    std::cerr << "usage: zener-spice-worker --netlist <file> --output <file.csv> [--inputs <schedule.json>]\n"
                 "       zener-spice-worker --ipc <shmFd> <controlFd>\n";
    return usageError;
}

}

int runWorker(int argc, char** argv)
{
    try {
        if (argc == 4 && std::string_view{argv[1]} == "--ipc") {
            const auto sharedMemory = parseDescriptor(argv[2]);
            const auto control = parseDescriptor(argv[3]);
            return sharedMemory && control ? runLive(*sharedMemory, *control) : printUsage();
        }
        const auto arguments = parseArguments(argc, argv);
        if (!arguments) {
            return printUsage();
        }
        return run(*arguments);
    } catch (const InvalidSchedule& error) {
        return fail(std::string("invalid input schedule: ") + error.what());
    } catch (const std::exception& error) {
        return fail(error.what());
    }
}

}
