#pragma once

#include "CircuitSignals.hpp"
#include "SpectrumWorker.hpp"

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/ISimulator.hpp>
#include <zener/instruments/Multimeter.hpp>
#include <zener/instruments/Oscilloscope.hpp>
#include <zener/session/ISession.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace zener::session {

class InstrumentBench {
public:
    InstrumentBench(const contracts::IComponentResolver& componentResolver, contracts::ISimulator& usedSimulator);

    std::optional<contracts::OscilloscopeSettings> oscilloscopeSettings(const contracts::Component& component) const;
    std::optional<contracts::MultimeterSettings> multimeterSettings(const contracts::Component& component) const;
    double maximumStep(const contracts::Circuit& circuit) const;

    void prepareRun(const contracts::Circuit& circuit);
    void sendTestSources() const;
    void configure(const contracts::Circuit& circuit, const contracts::Component& component);
    void observe(const contracts::Circuit& circuit);
    void stop();
    bool advance();

    instruments::OscilloscopeView view(const contracts::Component& component, std::size_t columns) const;
    ChannelSpectra spectra(const contracts::Component& component) const;
    instruments::MultimeterReading reading(const contracts::Component& component) const;

private:
    struct Oscilloscope {
        instruments::Oscilloscope device;
        std::array<contracts::FullSignal, instruments::oscilloscopeChannels> wired{};
        std::array<MeasuredSignal, instruments::oscilloscopeChannels> inputs{};
        ChannelSpectra spectra{};
        std::uint64_t revision{0};
        bool hasNewSamples{false};
    };

    struct Multimeter {
        instruments::Multimeter device;
        std::map<instruments::MeterInput, contracts::FullSignal> wired{};
        std::map<instruments::MeterInput, MeasuredSignal> inputs{};
        std::optional<std::string> testSource{};
    };

    std::optional<contracts::Instrument> instrumentOf(const contracts::Component& component,
                                                      const std::string& kind) const;
    void addOscilloscope(const contracts::Component& component, const contracts::Instrument& signals);
    void addMultimeter(const contracts::Component& component, const contracts::Instrument& signals);
    void connect(Oscilloscope& oscilloscope, const contracts::OscilloscopeSettings& settings,
                 const CircuitSignals& signals);
    static void connect(Multimeter& multimeter, const contracts::MultimeterSettings& settings,
                        const CircuitSignals& signals);
    void requestSignals() const;
    void sendTestSource(const Multimeter& multimeter) const;
    void distribute(const contracts::FullStream& stream);
    bool publishSpectra();
    void requestSpectra();
    template <typename Instruments>
    const typename Instruments::mapped_type* findActive(const Instruments& placed, const std::string& id) const;

    const contracts::IComponentResolver& resolver;
    contracts::ISimulator& simulator;
    double step{};
    std::uint64_t lastRevision{0};
    std::map<std::string, Oscilloscope> oscilloscopes{};
    std::map<std::string, Multimeter> multimeters{};
    SpectrumWorker worker{};
};

}
