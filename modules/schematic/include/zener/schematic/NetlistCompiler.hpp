#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace zener::schematic {

std::map<std::size_t, std::string> nameNets(const contracts::Circuit& circuit);

std::vector<std::string> compileNetlist(const contracts::Circuit& circuit,
                                        const contracts::IComponentResolver& resolver);

}
