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
        }
    }
    if (argc != 5 || arguments.netlist.empty() || arguments.output.empty()) {
        return std::nullopt;
    }
    return Arguments{fs::absolute(arguments.netlist), fs::absolute(arguments.output)};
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

    ~IsolatedHome()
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

int run(const Arguments& arguments)
{
    std::error_code notComparable;
    if (fs::equivalent(arguments.netlist, arguments.output, notComparable)) {
        return fail("the output would overwrite the netlist");
    }
    auto netlist = readLines(arguments.netlist);
    if (!netlist) {
        return fail("cannot read " + arguments.netlist.string());
    }
    const IsolatedHome home;
    const auto result = simulate(std::move(*netlist));
    if (!result) {
        return failure;
    }
    if (!writeCsv(arguments.output, *result)) {
        return fail("cannot write " + arguments.output.string());
    }
    return success;
}

}

int runWorker(int argc, char** argv)
{
    try {
        const auto arguments = parseArguments(argc, argv);
        if (!arguments) {
            std::cerr << "usage: zener-spice-worker --netlist <file> --output <file.csv>\n";
            return usageError;
        }
        return run(*arguments);
    } catch (const std::exception& error) {
        return fail(error.what());
    }
}

}
