#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>
#include <zener/contracts/WatchedLimit.hpp>

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace zener::schematic {

inline constexpr double longestStep = 20e-6;

std::map<std::size_t, std::string> nameNets(const contracts::Circuit& circuit);
std::set<std::size_t> findGroundedNets(const contracts::Circuit& circuit, const contracts::IComponentResolver& resolver);

std::vector<std::string> compileNetlist(const contracts::Circuit& circuit,
                                        const contracts::IComponentResolver& resolver,
                                        double maximumStep = longestStep);
std::vector<contracts::WatchedLimit> compileLimits(const contracts::Circuit& circuit,
                                                   const contracts::IComponentResolver& resolver);

}
