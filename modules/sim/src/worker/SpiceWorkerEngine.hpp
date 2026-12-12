#pragma once

#include "InputSchedule.hpp"

#include <optional>
#include <string>
#include <vector>

namespace zener::sim_worker {

struct SignalVector {
    std::string name;
    std::vector<double> values;
};

std::optional<std::vector<SignalVector>> simulate(std::vector<std::string> netlist, InputSchedule schedule);

}
