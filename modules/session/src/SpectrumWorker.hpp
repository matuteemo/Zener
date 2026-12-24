#pragma once

#include <zener/instruments/Oscilloscope.hpp>
#include <zener/instruments/SpectrumPace.hpp>
#include <zener/session/ISession.hpp>

#include <array>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace zener::session {

struct SpectrumJob {
    std::string instrumentId;
    std::uint64_t revision{};
    std::array<std::optional<instruments::SpectrumInput>, instruments::oscilloscopeChannels> inputs{};
};

struct SpectrumResult {
    std::string instrumentId;
    std::uint64_t revision{};
    ChannelSpectra spectra{};
};

class SpectrumWorker {
public:
    bool mayStart() const;
    void start(std::vector<SpectrumJob> jobs);
    std::vector<SpectrumResult> takeResults();

private:
    using Clock = instruments::SpectrumPace::Clock;

    struct Round {
        std::vector<SpectrumResult> results;
        Clock::time_point start;
        Clock::duration duration;
    };

    void work(const std::stop_token& stopping);

    std::mutex exchange;
    std::condition_variable_any requested;
    std::vector<SpectrumJob> pending;
    std::optional<Round> finished;
    instruments::SpectrumPace pace;
    bool isBusy{false};
    std::jthread thread;
};

}
