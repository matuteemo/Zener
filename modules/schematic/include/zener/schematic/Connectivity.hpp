#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>

namespace zener::schematic {

contracts::CircuitNets findNets(const contracts::Circuit& circuit);

}
