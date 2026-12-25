#pragma once

#include <zener/contracts/Formats.hpp>

#include <set>
#include <string>

namespace zener::schematic {

void moveProbes(contracts::Circuit& moved, const contracts::Circuit& original,
                const std::set<std::string>& elementIds, const contracts::Point& offset);

}
