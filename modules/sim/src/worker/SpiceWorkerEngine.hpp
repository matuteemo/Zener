#pragma once

#include "InputSchedule.hpp"
#include "LiveSession.hpp"

#include <optional>
#include <string>
#include <vector>

namespace zener::sim_worker {

struct SignalVector {
    std::string name;
    std::vector<double> values;
};

std::optional<std::vector<SignalVector>> simulate(std::vector<std::string> netlist, InputSchedule schedule);

[[noreturn]] void simulateLive(std::vector<std::string> netlist, LiveSession& live);

}
