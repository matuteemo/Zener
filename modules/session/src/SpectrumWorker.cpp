#include "SpectrumWorker.hpp"

#include <zener/calc/Spectrum.hpp>

#include <utility>

namespace zener::session {

namespace {

SpectrumResult compute(const SpectrumJob& job)
{
    SpectrumResult result{.instrumentId = job.instrumentId, .revision = job.revision};
    for (std::size_t channel = 0; channel < job.inputs.size(); ++channel) {
        if (const auto& input = job.inputs[channel]) {
            result.spectra[channel] =
                calc::spectrumOf(input->values, input->sampleRate, input->points, input->highestPeakFrequency);
        }
    }
    return result;
}

}

bool SpectrumWorker::mayStart() const
{
    return !isBusy && pace.mayStart(Clock::now());
}

void SpectrumWorker::start(std::vector<SpectrumJob> jobs)
{
    isBusy = true;
    {
        const std::lock_guard lock(exchange);
        pending = std::move(jobs);
    }
    requested.notify_one();
    if (!thread.joinable()) {
        thread = std::jthread([this](const std::stop_token& stopping) { work(stopping); });
    }
}

std::vector<SpectrumResult> SpectrumWorker::takeResults()
{
    std::optional<Round> round;
    {
        const std::lock_guard lock(exchange);
        round = std::exchange(finished, std::nullopt);
    }
    if (!round) {
        return {};
    }
    isBusy = false;
    pace.recordRound(round->start, round->duration);
    return std::move(round->results);
}

void SpectrumWorker::work(const std::stop_token& stopping)
{
    std::unique_lock lock(exchange);
    while (requested.wait(lock, stopping, [this] { return !pending.empty(); })) {
        const auto jobs = std::exchange(pending, {});
        lock.unlock();
        Round round{.results = {}, .start = Clock::now(), .duration = {}};
        for (const auto& job : jobs) {
            if (stopping.stop_requested()) {
                return;
            }
            round.results.push_back(compute(job));
        }
        round.duration = Clock::now() - round.start;
        lock.lock();
        finished = std::move(round);
    }
}

}
