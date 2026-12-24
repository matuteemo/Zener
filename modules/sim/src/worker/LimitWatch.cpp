#include "LimitWatch.hpp"

#include "InputSchedule.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace zener::sim_worker {

using sim::ipc::Overload;
using sim::ipc::Quantity;

namespace {

constexpr double currentAverageSeconds = 0.01;
constexpr double powerAverageSeconds = 1.0;
constexpr double reportIntervalSeconds = 0.1;
constexpr std::string_view ground{"0"};

double weightOf(Quantity quantity, double elapsed)
{
    if (quantity == Quantity::Voltage) {
        return 1.0;
    }
    return -std::expm1(-elapsed / (quantity == Quantity::Current ? currentAverageSeconds : powerAverageSeconds));
}

std::optional<std::size_t> positionOf(const std::string& signal, const std::vector<std::string>& vectors)
{
    const auto name = lowercase(signal);
    const auto found = std::ranges::find_if(vectors, [&](const auto& vector) {
        const auto candidate = lowercase(vector);
        return candidate == name || candidate == "v(" + name + ")";
    });
    return found == vectors.end() ? std::nullopt : std::optional(static_cast<std::size_t>(found - vectors.begin()));
}

bool isMeasured(const std::string& signal)
{
    return !signal.empty() && signal != ground;
}

}

std::string LimitWatch::bind(const std::vector<std::string>& vectors)
{
    std::string missing;
    for (std::size_t index = 0; index < pending.size(); ++index) {
        Watched entry{.limit = pending[index], .id = static_cast<std::uint32_t>(index)};
        entry.signal = positionOf(entry.limit.signal, vectors);
        entry.reference = positionOf(entry.limit.reference, vectors);
        bool complete = true;
        for (const auto& [name, position] :
             {std::pair{entry.limit.signal, entry.signal}, std::pair{entry.limit.reference, entry.reference}}) {
            if (isMeasured(name) && !position) {
                missing += (missing.empty() ? "'" : ", '") + name + "'";
                complete = false;
            }
        }
        if (complete) {
            watched.push_back(std::move(entry));
        }
    }
    pending.clear();
    return missing;
}

std::vector<Overload> LimitWatch::update(double time, const ValueAt& valueAt)
{
    std::vector<Overload> overloads;
    const double elapsed = time - previousTime.value_or(time);
    previousTime = time;
    for (auto& entry : watched) {
        const double difference = (entry.signal ? valueAt(*entry.signal) : 0.0)
                                  - (entry.reference ? valueAt(*entry.reference) : 0.0);
        const double value = entry.limit.eitherSign ? std::abs(difference) : difference;
        entry.average += (value - entry.average) * weightOf(entry.limit.quantity, elapsed);
        if (entry.average > std::max(entry.limit.maximum, entry.highest)) {
            entry.highest = entry.average;
            entry.highestTime = time;
        }
        const bool isDue = entry.reported == 0.0 || time - entry.reportTime >= reportIntervalSeconds;
        if (entry.highest > entry.reported && isDue) {
            entry.reported = entry.highest;
            entry.reportTime = time;
            overloads.push_back({entry.id, entry.highestTime, entry.highest});
        }
    }
    return overloads;
}

}
