#pragma once

#include <zener/contracts/Formats.hpp>

#include <cstddef>
#include <vector>

namespace zener::schematic {

std::vector<contracts::Point> routeWithFirstPointAt(const contracts::Point& target, std::size_t wire,
                                                    const contracts::Circuit& circuit);
std::vector<contracts::Point> routeWithLastPointAt(const contracts::Point& target, std::size_t wire,
                                                   const contracts::Circuit& circuit);

}
