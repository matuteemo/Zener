#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>

namespace zener::schematic {

void placeProbe(contracts::Circuit& circuit, const contracts::PlaceProbe& placement,
                const contracts::IComponentResolver& resolver);
void moveProbe(contracts::Circuit& circuit, const contracts::MoveProbe& movement,
               const contracts::IComponentResolver& resolver);
void labelProbe(contracts::Circuit& circuit, const contracts::SetProbeLabel& edition);
void forgetProbesOfMissingComponents(contracts::Circuit& circuit);

}
