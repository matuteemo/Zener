#include "SpiceWorkerEngine.hpp"

#include "IsolatedDirectory.hpp"

#include <ngspice/sharedspice.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string_view>
#include <utility>

namespace zener::sim_worker {

namespace {

constexpr std::string_view errorStream{"stderr "};
constexpr std::string_view missingSpinitWarning{"Warning: can't find the initialization file spinit."};
constexpr std::array<std::string_view, 4> fatalPrefixes{"Error:", "Error on line", "Fatal error:", "Internal Error:"};
constexpr std::array<std::string_view, 3> fatalFragments{"simulation(s) aborted", "cannot recover", "ignored!"};

using AbortStartup = std::function<void(const std::string&)>;

struct Startup {
    IsolatedDirectory directory;
    AbortStartup abort;
};

struct Session {
    bool reportedError{false};
    bool requestedExit{false};
    std::string firstFailure;
    std::optional<Startup> startup;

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
    if (!session.reportedError && isFatal(line)) {
        session.reportedError = true;
        session.firstFailure = line;
    }
    return 0;
}

void abortStartup()
{
    const auto abort = std::move(session.startup->abort);
    session.startup.reset();
    abort("ngspice could not start: " + session.firstFailure);
}

int onControlledExit(int status, NG_BOOL, NG_BOOL, int, void*)
{
    const std::string request = "ngspice requested exit with status " + std::to_string(status);
    std::cerr << "zener-spice-worker: " << request << '\n';
    session.requestedExit = true;
    if (session.firstFailure.empty()) {
        session.firstFailure = request;
    }
    if (session.startup) {
        abortStartup();
    }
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

struct LivePlayback {
    LiveSession& live;
    bool adaptsStep{false};
    std::set<std::string, std::less<>> selection;
    std::map<std::string, Ramp, std::less<>> inputs;
    std::map<std::string, std::uint32_t, std::less<>> channelIds;
};

constexpr double rampStepSeconds = 2e-6;

int onLiveStep(double time, double* step, double, int, int, int location, void* userData)
{
    const auto& playback = *static_cast<LivePlayback*>(userData);
    const auto& inputs = playback.inputs;
    const bool ramping =
        std::ranges::any_of(inputs, [time](const auto& input) { return input.second.changesAfter(time); });
    if (location != 0) {
        return 0;
    }
    if (playback.adaptsStep) {
        *step = std::min(*step, playback.live.stepLimitSeconds());
    }
    if (ramping) {
        *step = std::min(*step, rampStepSeconds);
    }
    return 0;
}

int onLiveSource(double* value, double time, char* name, int, void* userData)
{
    auto& inputs = static_cast<LivePlayback*>(userData)->inputs;
    *value = inputs.try_emplace(name).first->second.valueAt(time);
    return 0;
}

std::string unknownChannels(const LivePlayback& playback, const std::set<std::string, std::less<>>& known)
{
    std::string names;
    for (const auto& name : playback.selection) {
        if (!known.contains(name)) {
            names += (names.empty() ? "'" : ", '") + name + "'";
        }
    }
    return names;
}

int onLiveChannels(pvecinfoall plot, int, void* userData)
{
    auto& playback = *static_cast<LivePlayback*>(userData);
    if (!playback.channelIds.empty()) {
        playback.live.fail("expected exactly one analysis");
    }
    sim::ipc::ChannelTable table;
    std::set<std::string, std::less<>> known;
    for (int index = 0; index < plot->veccount; ++index) {
        const std::string name = plot->vecs[index]->vecname;
        if (name == "time") {
            continue;
        }
        const std::string comparable = lowercase(name);
        known.insert(comparable);
        if (playback.selection.empty() || playback.selection.contains(comparable)) {
            const auto id = static_cast<std::uint32_t>(index);
            table.channels.push_back({id, name});
            playback.channelIds.emplace(name, id);
        }
    }
    if (const auto missing = unknownChannels(playback, known); !missing.empty()) {
        const std::string reason = "the circuit has no channel named " + missing;
        if (table.channels.empty()) {
            playback.live.fail(reason);
        }
        playback.live.reportError(reason);
    }
    playback.live.publishChannels(table);
    return 0;
}

void applyInput(LivePlayback& playback, const sim::ipc::SetInput& input, double time)
{
    const auto found = playback.inputs.find(lowercase(input.source));
    if (found == playback.inputs.end()) {
        playback.live.reportError("invalid input: '" + input.source + "' is not declared external in the netlist");
        return;
    }
    found->second = Ramp{time, found->second.valueAt(time), input.value};
}

int onLiveData(pvecvaluesall data, int, int, void* userData)
{
    auto& playback = *static_cast<LivePlayback*>(userData);
    const std::span vectors(data->vecsa, static_cast<std::size_t>(data->veccount));
    const auto scale = std::ranges::find(vectors, std::string_view{"time"}, &vecvalues::name);
    const double time = scale == vectors.end() ? 0.0 : (*scale)->creal;
    for (const auto* vector : vectors) {
        const auto channel = playback.channelIds.find(std::string_view{vector->name});
        if (channel != playback.channelIds.end()) {
            playback.live.publishSample({time, channel->second, 0U, vector->creal});
        }
    }
    for (const auto& input : playback.live.awaitInputs(time)) {
        applyInput(playback, input, time);
    }
    return 0;
}

void initialize(SendData* onData, SendInitData* onChannels, void* userData, AbortStartup abort)
{
    session.startup.emplace();
    session.startup->abort = std::move(abort);
    ngSpice_Init(onOutput, nullptr, onControlledExit, onData, onChannels, nullptr, userData);
    if (session.broken()) {
        abortStartup();
    }
    session.startup.reset();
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

bool runNetlist(std::vector<std::string>& netlist)
{
    std::vector<char*> lines;
    for (auto& line : netlist) {
        lines.push_back(line.data());
    }
    lines.push_back(nullptr);
    ngSpice_Circ(lines.data());
    if (!session.broken()) {
        command("run");
    }
    return !session.broken();
}

}

std::optional<std::vector<SignalVector>> simulate(std::vector<std::string> netlist, InputSchedule schedule)
{
    if (netlist.empty()) {
        return fail("the netlist is empty");
    }

    ExternalSourceRegistry registry(schedule.sources());
    Playback playback{schedule, registry};
    int identifier = 0;
    initialize(nullptr, nullptr, nullptr, [](const std::string& reason) {
        fail(reason);
        std::_Exit(EXIT_FAILURE);
    });
    ngSpice_Init_Sync(onExternalSource, onExternalSource, nullptr, &identifier, &playback);
    if (!runNetlist(netlist)) {
        return fail("the simulation failed");
    }
    auto result = collectResult();
    command("destroy all");
    command("remcirc");
    return checkedSources(schedule, registry, std::move(result));
}

void simulateLive(LiveSession& live)
{
    LivePlayback playback{live, false, {}, {}, {}};
    int identifier = 0;
    try {
        initialize(onLiveData, onLiveChannels, &playback, [&live](const std::string& reason) { live.refuse(reason); });
    } catch (const std::exception& error) {
        live.refuse(error.what());
    }
    ngSpice_Init_Sync(onLiveSource, onLiveSource, onLiveStep, &identifier, &playback);
    auto request = live.start();
    playback.adaptsStep = request.mode == sim::ipc::Mode::RealTime;
    for (const auto& channel : request.channels) {
        playback.selection.insert(lowercase(channel));
    }
    request.netlist.insert(request.netlist.begin() + 1, ".save none");
    if (playback.adaptsStep) {
        request.netlist.insert(request.netlist.begin() + 1, ".options reltol=1e-2");
    }
    if (!runNetlist(request.netlist)) {
        live.fail("the simulation failed: " + session.firstFailure);
    }
    if (playback.channelIds.empty()) {
        live.fail("the simulation produced no data");
    }
    live.finish();
}

}
