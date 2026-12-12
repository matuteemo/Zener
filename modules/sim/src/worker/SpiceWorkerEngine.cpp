#include "SpiceWorkerEngine.hpp"

#include <ngspice/sharedspice.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <string_view>

namespace zener::sim_worker {

namespace {

constexpr std::string_view errorStream{"stderr "};
constexpr std::string_view missingSpinitWarning{"Warning: can't find the initialization file spinit."};
constexpr std::array<std::string_view, 4> fatalPrefixes{"Error:", "Error on line", "Fatal error:", "Internal Error:"};
constexpr std::array<std::string_view, 3> fatalFragments{"simulation(s) aborted", "cannot recover", "ignored!"};

struct Session {
    bool reportedError{false};
    bool requestedExit{false};

    bool broken() const { return reportedError || requestedExit; }
};

Session session;

bool isFatal(std::string_view line)
{
    return std::ranges::any_of(fatalPrefixes, [line](auto prefix) { return line.starts_with(prefix); })
        || std::ranges::any_of(fatalFragments,
                               [line](auto fragment) { return line.find(fragment) != std::string_view::npos; });
}

int onOutput(char* text, int, void*)
{
    std::string_view line{text};
    if (!line.starts_with(errorStream)) {
        return 0;
    }
    line.remove_prefix(errorStream.size());
    if (line == missingSpinitWarning) {
        return 0;
    }
    std::cerr << line << '\n';
    session.reportedError = session.reportedError || isFatal(line);
    return 0;
}

int onControlledExit(int status, NG_BOOL, NG_BOOL, int, void*)
{
    std::cerr << "zener-spice-worker: ngspice requested exit with status " << status << '\n';
    session.requestedExit = true;
    return 0;
}

struct Playback {
    InputSchedule& schedule;
    ExternalSourceRegistry& registry;
};

int onExternalSource(double* value, double time, char* name, int, void* userData)
{
    auto& playback = *static_cast<Playback*>(userData);
    playback.schedule.publishDue(playback.registry, time);
    *value = playback.registry.valueAt(name, time);
    return 0;
}

void command(std::string text)
{
    ngSpice_Command(text.data());
}

std::nullopt_t fail(std::string_view reason)
{
    std::cerr << "zener-spice-worker: " << reason << '\n';
    return std::nullopt;
}

std::size_t countAnalysisPlots()
{
    std::size_t count = 0;
    for (char** plot = ngSpice_AllPlots(); *plot != nullptr; ++plot) {
        count += std::string_view{*plot} == "const" ? 0u : 1u;
    }
    return count;
}

std::optional<std::vector<SignalVector>> readPlot(std::string plot)
{
    std::vector<SignalVector> vectors;
    for (char** name = ngSpice_AllVecs(plot.data()); *name != nullptr; ++name) {
        const pvector_info info = ngGet_Vec_Info(*name);
        if (info == nullptr || info->v_realdata == nullptr || info->v_length <= 0) {
            return fail("the simulation produced no data");
        }
        vectors.push_back({*name, {info->v_realdata, info->v_realdata + info->v_length}});
    }
    if (vectors.empty()) {
        return fail("the simulation produced no data");
    }
    return vectors;
}

std::optional<std::vector<SignalVector>> withTimeFirst(std::vector<SignalVector> vectors, bool isOperatingPoint)
{
    if (isOperatingPoint) {
        vectors.insert(vectors.begin(), {"time", {0.0}});
    } else {
        const auto time = std::ranges::find(vectors, "time", &SignalVector::name);
        if (time == vectors.end()) {
            return fail("the transient result has no time vector");
        }
        std::rotate(vectors.begin(), time, time + 1);
    }
    const auto samples = vectors.front().values.size();
    if (std::ranges::any_of(vectors, [samples](const auto& vector) { return vector.values.size() != samples; })) {
        return fail("the result vectors have different lengths");
    }
    return vectors;
}

std::optional<std::vector<SignalVector>> checkedSources(const InputSchedule& schedule,
                                                       const ExternalSourceRegistry& registry,
                                                       std::optional<std::vector<SignalVector>> result)
{
    for (const auto& source : schedule.sources()) {
        if (!registry.requested(source)) {
            return fail("invalid input schedule: '" + source + "' is not declared external in the netlist");
        }
    }
    return result;
}

std::optional<std::vector<SignalVector>> collectResult()
{
    const std::string plot = ngSpice_CurPlot();
    auto vectors = readPlot(plot);
    if (!vectors) {
        return std::nullopt;
    }
    if (const auto analyses = countAnalysisPlots(); analyses != 1) {
        return fail("expected exactly one analysis, found " + std::to_string(analyses));
    }
    const bool isOperatingPoint = plot.starts_with("op");
    if (!isOperatingPoint && !plot.starts_with("tran")) {
        return fail("unsupported analysis '" + plot + "', only .op and .tran are supported");
    }
    return withTimeFirst(std::move(*vectors), isOperatingPoint);
}

}

std::optional<std::vector<SignalVector>> simulate(std::vector<std::string> netlist, InputSchedule schedule)
{
    if (netlist.empty()) {
        return fail("the netlist is empty");
    }
    std::vector<char*> lines;
    for (auto& line : netlist) {
        lines.push_back(line.data());
    }
    lines.push_back(nullptr);

    ExternalSourceRegistry registry(schedule.sources());
    Playback playback{schedule, registry};
    int identifier = 0;
    ngSpice_Init(onOutput, nullptr, onControlledExit, nullptr, nullptr, nullptr, nullptr);
    ngSpice_Init_Sync(onExternalSource, onExternalSource, nullptr, &identifier, &playback);
    ngSpice_Circ(lines.data());
    if (!session.broken()) {
        command("run");
    }
    if (session.broken()) {
        return fail("the simulation failed");
    }
    auto result = collectResult();
    command("destroy all");
    command("remcirc");
    return checkedSources(schedule, registry, std::move(result));
}

}
