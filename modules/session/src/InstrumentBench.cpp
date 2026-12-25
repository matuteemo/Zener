#include "InstrumentBench.hpp"

#include "ComponentNames.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/instruments/SpectrumLimits.hpp>
#include <zener/schematic/NetlistCompiler.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace zener::session {

namespace {

using contracts::Component;
using contracts::FullSignal;
using contracts::FullStream;
using contracts::SimulationState;
using instruments::MeterInput;

using Trace = std::vector<contracts::Sample>;

Trace silenceDuring(const FullStream& stream)
{
    Trace longest;
    for (const auto& [signal, samples] : stream.samples) {
        if (samples.size() > longest.size()) {
            longest = samples;
        }
    }
    for (auto& sample : longest) {
        sample.value = 0.0;
    }
    return longest;
}

const Trace& traceOf(const FullStream& stream, const MeasuredSignal& signal, const Trace& silence)
{
    static const Trace none;
    if (!signal) {
        return silence;
    }
    const auto found = stream.samples.find(*signal);
    return found == stream.samples.end() ? none : found->second;
}

bool changesSpectrum(const contracts::OscilloscopeSettings& before, const contracts::OscilloscopeSettings& after)
{
    const auto changesChannel = [](const auto& previous, const auto& next) {
        return previous.bandwidth != next.bandwidth || previous.source != next.source;
    };
    return before.spectrum != after.spectrum || before.sample_rate != after.sample_rate ||
           changesChannel(before.channel_1, after.channel_1) || changesChannel(before.channel_2, after.channel_2);
}

}

InstrumentBench::InstrumentBench(const contracts::IComponentResolver& componentResolver,
                                 contracts::ISimulator& usedSimulator)
    : resolver{componentResolver}, simulator{usedSimulator}
{
}

std::optional<contracts::Instrument> InstrumentBench::instrumentOf(const Component& component,
                                                                   const std::string& kind) const
{
    const auto descriptor = resolver.resolve(component.library_id);
    const bool isKind = descriptor && descriptor->instrument && descriptor->instrument->kind == kind;
    return isKind ? descriptor->instrument : std::nullopt;
}

std::optional<contracts::OscilloscopeSettings> InstrumentBench::oscilloscopeSettings(const Component& component) const
{
    if (!instrumentOf(component, "oscilloscope")) {
        return std::nullopt;
    }
    return component.oscilloscope.value_or(instruments::defaultOscilloscope());
}

std::optional<contracts::MultimeterSettings> InstrumentBench::multimeterSettings(const Component& component) const
{
    if (!instrumentOf(component, "multimeter")) {
        return std::nullopt;
    }
    return component.multimeter.value_or(instruments::defaultMultimeter());
}

double InstrumentBench::maximumStep(const contracts::Circuit& circuit) const
{
    double shortest = schematic::longestStep;
    for (const auto& component : circuit.components) {
        if (const auto settings = oscilloscopeSettings(component)) {
            shortest = std::min(shortest, instruments::neededStep(*settings));
        }
        if (const auto settings = multimeterSettings(component)) {
            shortest = std::min(shortest, 1.0 / settings->sample_rate);
        }
    }
    return shortest;
}

void InstrumentBench::prepareRun(const contracts::Circuit& circuit)
{
    stop();
    step = maximumStep(circuit);
    for (const auto& component : circuit.components) {
        if (const auto signals = instrumentOf(component, "oscilloscope")) {
            addOscilloscope(component, *signals);
        }
        if (const auto signals = instrumentOf(component, "multimeter")) {
            addMultimeter(component, *signals);
        }
    }
    connect({circuit, resolver});
    requestSignals();
}

void InstrumentBench::addOscilloscope(const Component& component, const contracts::Instrument& signals)
{
    Oscilloscope added{.device = instruments::Oscilloscope{*oscilloscopeSettings(component)},
                       .revision = ++lastRevision};
    added.device.startRun(step);
    for (std::size_t channel = 0; channel < std::min(added.wired.size(), signals.voltages.size()); ++channel) {
        added.wired[channel] = {.name = sourceName(signals.voltages[channel], component), .isCurrent = false};
    }
    oscilloscopes.emplace(component.id, std::move(added));
}

void InstrumentBench::addMultimeter(const Component& component, const contracts::Instrument& signals)
{
    const auto inputResistance = component.parameters.find("input_resistance");
    Multimeter added{.device = {*multimeterSettings(component),
                                inputResistance == component.parameters.end() ? INFINITY : inputResistance->second}};
    added.device.startRun(step);
    if (!signals.voltages.empty()) {
        added.wired[MeterInput::Voltage] = {.name = sourceName(signals.voltages[0], component), .isCurrent = false};
    }
    constexpr std::array currentInputs{MeterInput::Current, MeterInput::TestCurrent};
    for (std::size_t input = 0; input < std::min(currentInputs.size(), signals.currents.size()); ++input) {
        added.wired[currentInputs[input]] = {.name = sourceName(signals.currents[input], component),
                                             .isCurrent = true};
    }
    if (signals.test_source) {
        added.testSource = sourceName(*signals.test_source, component);
    }
    multimeters.emplace(component.id, std::move(added));
}

void InstrumentBench::connect(const CircuitSignals& signals)
{
    for (auto& [id, oscilloscope] : oscilloscopes) {
        const auto& settings = oscilloscope.device.settings();
        oscilloscope.inputs = {signals.observe(settings.channel_1.source, oscilloscope.wired[0]),
                               signals.observe(settings.channel_2.source, oscilloscope.wired[1])};
    }
    for (auto& [id, multimeter] : multimeters) {
        const auto& settings = multimeter.device.settings();
        const auto observed = settings.function == "current" ? MeterInput::Current : MeterInput::Voltage;
        for (const auto& [input, wired] : multimeter.wired) {
            multimeter.inputs[input] = signals.observe(input == observed ? settings.source : std::nullopt, wired);
        }
    }
}

void InstrumentBench::requestSignals() const
{
    std::set<FullSignal> signals;
    for (const auto& [id, oscilloscope] : oscilloscopes) {
        for (std::size_t channel = 0; channel < oscilloscope.inputs.size(); ++channel) {
            signals.insert(oscilloscope.inputs[channel].value_or(oscilloscope.wired[channel]));
        }
    }
    for (const auto& [id, multimeter] : multimeters) {
        for (const auto& [input, signal] : multimeter.inputs) {
            signals.insert(signal.value_or(multimeter.wired.at(input)));
        }
    }
    simulator.setFullSignals({signals.begin(), signals.end()});
}

void InstrumentBench::sendTestSource(const Multimeter& multimeter) const
{
    if (multimeter.testSource) {
        simulator.setInput(*multimeter.testSource, multimeter.device.settings().function == "resistance" ? 1.0 : 0.0);
    }
}

void InstrumentBench::sendTestSources() const
{
    for (const auto& [id, multimeter] : multimeters) {
        sendTestSource(multimeter);
    }
}

void InstrumentBench::configure(const contracts::Circuit& circuit, const Component& component)
{
    if (const auto found = oscilloscopes.find(component.id); found != oscilloscopes.end()) {
        auto& oscilloscope = found->second;
        const auto settings = *oscilloscopeSettings(component);
        if (changesSpectrum(oscilloscope.device.settings(), settings)) {
            oscilloscope.spectra = {};
            oscilloscope.revision = ++lastRevision;
            oscilloscope.hasNewSamples = true;
        }
        oscilloscope.device.configure(settings);
    }
    if (const auto found = multimeters.find(component.id); found != multimeters.end()) {
        found->second.device.configure(*multimeterSettings(component));
        sendTestSource(found->second);
    }
    connect({circuit, resolver});
    requestSignals();
}

void InstrumentBench::stop()
{
    oscilloscopes.clear();
    multimeters.clear();
}

bool InstrumentBench::advance()
{
    distribute(simulator.takeFullStream());
    const bool hasNewSpectra = publishSpectra();
    requestSpectra();
    return hasNewSpectra;
}

void InstrumentBench::distribute(const FullStream& stream)
{
    const auto silence = silenceDuring(stream);
    for (auto& [id, oscilloscope] : oscilloscopes) {
        if (stream.isIncomplete) {
            oscilloscope.device.markLoss();
        }
        for (std::size_t channel = 0; channel < oscilloscope.inputs.size(); ++channel) {
            const auto& samples = traceOf(stream, oscilloscope.inputs[channel], silence);
            oscilloscope.device.add(channel, samples);
            oscilloscope.hasNewSamples |= !samples.empty();
        }
    }
    for (auto& [id, multimeter] : multimeters) {
        for (const auto& [input, signal] : multimeter.inputs) {
            multimeter.device.add(input, traceOf(stream, signal, silence));
        }
    }
}

bool InstrumentBench::publishSpectra()
{
    bool isPublished = false;
    for (auto& result : worker.takeResults()) {
        const auto found = oscilloscopes.find(result.instrumentId);
        if (found != oscilloscopes.end() && found->second.revision == result.revision) {
            found->second.spectra = std::move(result.spectra);
            isPublished = true;
        }
    }
    return isPublished;
}

void InstrumentBench::requestSpectra()
{
    if (!worker.mayStart()) {
        return;
    }
    std::vector<SpectrumJob> jobs;
    for (auto& [id, oscilloscope] : oscilloscopes) {
        if (!oscilloscope.hasNewSamples) {
            continue;
        }
        SpectrumJob job{.instrumentId = id, .revision = oscilloscope.revision};
        for (std::size_t channel = 0; channel < job.inputs.size(); ++channel) {
            job.inputs[channel] = oscilloscope.device.spectrumInput(channel);
        }
        if (std::ranges::any_of(job.inputs, [](const auto& input) { return input.has_value(); })) {
            oscilloscope.hasNewSamples = false;
            jobs.push_back(std::move(job));
        }
    }
    if (!jobs.empty()) {
        worker.start(std::move(jobs));
    }
}

template <typename Instruments>
const typename Instruments::mapped_type* InstrumentBench::findActive(const Instruments& placed,
                                                                     const std::string& id) const
{
    const auto state = simulator.state();
    const bool isActive = state == SimulationState::Running || state == SimulationState::Paused;
    const auto found = placed.find(id);
    return isActive && found != placed.end() ? &found->second : nullptr;
}

instruments::OscilloscopeView InstrumentBench::view(const Component& component, std::size_t columns) const
{
    const auto* found = findActive(oscilloscopes, component.id);
    return found == nullptr ? instruments::Oscilloscope{*oscilloscopeSettings(component)}.view(columns)
                            : found->device.view(columns);
}

ChannelSpectra InstrumentBench::spectra(const Component& component) const
{
    const auto* found = findActive(oscilloscopes, component.id);
    return found == nullptr ? ChannelSpectra{} : found->spectra;
}

instruments::MultimeterReading InstrumentBench::reading(const Component& component) const
{
    const auto* found = findActive(multimeters, component.id);
    return found == nullptr ? instruments::MultimeterReading{} : found->device.reading();
}

}
