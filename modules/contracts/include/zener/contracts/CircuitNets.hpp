#pragma once

#include <cstddef>
#include <vector>

namespace zener::contracts {

struct CircuitNets {
    std::vector<std::vector<std::size_t>> componentPins{};
    std::vector<std::size_t> wires{};
};

}
