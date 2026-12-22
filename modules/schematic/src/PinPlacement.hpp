#pragma once

#include <zener/contracts/Formats.hpp>

#include <vector>

namespace zener::schematic {

std::vector<contracts::Pin> placePins(const std::vector<contracts::Pin>& offsets,
                                      const contracts::PlaceComponent& placement);

}
