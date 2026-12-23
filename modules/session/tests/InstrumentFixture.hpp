#pragma once

#include "SessionFixture.hpp"

#include <zener/instruments/Settings.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <string>
#include <vector>

namespace zener::session::samples {

inline constexpr int oscilloscope = 11;
inline constexpr int multimeter = 12;

inline const contracts::FullSignal firstChannel{.name = "XSC1_1", .isCurrent = false};
inline const contracts::FullSignal secondChannel{.name = "XSC1_2", .isCurrent = false};
inline const contracts::FullSignal meterVoltage{.name = "XMM1_v", .isCurrent = false};
inline const contracts::FullSignal shuntCurrent{.name = "VXMM1_shunt", .isCurrent = true};
inline const contracts::FullSignal testCurrent{.name = "VXMM1_test", .isCurrent = true};

inline std::vector<contracts::Sample> sineSteps(double amplitude, double frequency, double seconds)
{
    constexpr double step = 20e-6;
    std::vector<contracts::Sample> trace;
    const auto count = static_cast<std::size_t>(std::llround(seconds / step));
    for (std::size_t index = 0; index < count; ++index) {
        const double time = static_cast<double>(index) * step;
        trace.push_back({.time = time, .value = amplitude * std::sin(2.0 * std::numbers::pi * frequency * time)});
    }
    return trace;
}

class InstrumentSessionTests : public SessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(SessionTests::SetUp());
        ASSERT_TRUE(accepts(place(oscilloscope, "XSC1", "oscilloscope", at(20, 10))));
        ASSERT_TRUE(accepts(place(multimeter, "XMM1", "multimeter", at(40, 10))));
    }

    CommandResult configure(const std::function<void(contracts::OscilloscopeSettings&)>& change)
    {
        auto settings = instruments::defaultOscilloscope();
        change(settings);
        return session->execute(
            contracts::ConfigureOscilloscope{.component_id = uuid(oscilloscope), .settings = settings});
    }

    CommandResult configureMeter(const std::function<void(contracts::MultimeterSettings&)>& change)
    {
        auto settings = instruments::defaultMultimeter();
        change(settings);
        return session->execute(contracts::ConfigureMultimeter{.component_id = uuid(multimeter), .settings = settings});
    }

    void deliver(const contracts::FullSignal& signal, std::vector<contracts::Sample> trace)
    {
        simulator.stream.samples[signal] = std::move(trace);
        session->advance();
    }
};

}
