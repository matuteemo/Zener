#include "PinPlacement.hpp"

#include "Geometry.hpp"

#include <cstdint>

namespace zener::schematic {

namespace {

using contracts::Point;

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
        return translate(origin, offset);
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
