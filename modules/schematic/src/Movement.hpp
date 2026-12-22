#pragma once

#include <zener/contracts/Formats.hpp>

#include <set>
#include <string>

namespace zener::schematic {

contracts::Circuit moveElements(contracts::Circuit circuit, const std::set<std::string>& elementIds,
                                const contracts::Point& offset);

}
