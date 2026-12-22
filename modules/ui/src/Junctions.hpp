#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>

#include <cstddef>
#include <vector>

namespace zener::ui {

struct Junction {
    contracts::Point position;
    std::size_t net;
};

std::vector<Junction> findJunctions(const contracts::Circuit& circuit, const contracts::CircuitNets& nets);

}
