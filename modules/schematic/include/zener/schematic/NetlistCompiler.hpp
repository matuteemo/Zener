#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>

#include <string>
#include <vector>

namespace zener::schematic {

std::vector<std::string> compileNetlist(const contracts::Circuit& circuit,
                                        const contracts::IComponentResolver& resolver);

}
