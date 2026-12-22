#pragma once

#include <zener/contracts/Formats.hpp>

#include <cstddef>
#include <vector>

namespace zener::schematic {

struct Nets {
    std::vector<std::vector<std::size_t>> componentPins;
    std::vector<std::size_t> wires;
};

Nets findNets(const contracts::Circuit& circuit);

}
