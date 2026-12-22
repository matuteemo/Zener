#pragma once

#include <zener/contracts/Formats.hpp>

#include <cstdint>
#include <span>

namespace zener::schematic {

using Path = std::span<const contracts::Point>;

std::int64_t add(std::int64_t left, std::int64_t right);
std::int64_t subtract(std::int64_t left, std::int64_t right);
contracts::Point translate(const contracts::Point& point, const contracts::Point& offset);
bool liesOn(const contracts::Point& point, Path path);

}
