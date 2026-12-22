#include "PinPlacement.hpp"

#include <zener/schematic/InvalidCircuit.hpp>

#include <cstdint>

namespace zener::schematic {

namespace {

using contracts::Point;

[[noreturn]] void rejectRange()
{
    throw InvalidCircuit("a pin is outside the range of the coordinates");
}

std::int64_t add(std::int64_t left, std::int64_t right)
{
    std::int64_t sum{};
    if (__builtin_add_overflow(left, right, &sum)) {
        rejectRange();
    }
    return sum;
}

std::int64_t subtract(std::int64_t left, std::int64_t right)
{
    std::int64_t difference{};
    if (__builtin_sub_overflow(left, right, &difference)) {
        rejectRange();
    }
    return difference;
}

Point placePoint(const Point& origin, const Point& offset, std::int64_t clockwiseDegrees)
{
    switch (clockwiseDegrees) {
    case 90:
        return {.x = subtract(origin.x, offset.y), .y = add(origin.y, offset.x)};
    case 180:
        return {.x = subtract(origin.x, offset.x), .y = subtract(origin.y, offset.y)};
    case 270:
        return {.x = add(origin.x, offset.y), .y = subtract(origin.y, offset.x)};
    default:
        return {.x = add(origin.x, offset.x), .y = add(origin.y, offset.y)};
    }
}

}

std::vector<contracts::Pin> placePins(const std::vector<contracts::Pin>& offsets,
                                      const contracts::PlaceComponent& placement)
{
    auto pins = offsets;
    for (auto& pin : pins) {
        pin.position = placePoint(placement.position, pin.position, placement.rotation);
    }
    return pins;
}

}
