#pragma once

#include "ExternalSourceRegistry.hpp"

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace zener::sim_worker {

inline constexpr double minimumChangeSpacingSeconds = 2 * rampSeconds;

class InvalidSchedule : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string lowercase(std::string text);

struct InputChange {
    std::string source;
    double time{0.0};
    double value{0.0};
};

class InputSchedule {
public:
    static InputSchedule load(const std::filesystem::path& path);

    std::vector<std::string> sources() const;

    void publishDue(ExternalSourceRegistry& registry, double time);

private:
    std::vector<InputChange> changes;
    std::size_t published{0};
};

}
