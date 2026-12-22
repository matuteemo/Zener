#include "Geometry.hpp"

#include <zener/schematic/InvalidCircuit.hpp>

#include <algorithm>
#include <cstddef>

namespace zener::schematic {

namespace {

using contracts::Point;

[[noreturn]] void rejectRange()
{
    throw InvalidCircuit("a point is outside the range of the coordinates");
}

bool liesBetween(const Point& point, const Point& start, const Point& end)
{
    const auto [left, right] = std::minmax(start.x, end.x);
    const auto [top, bottom] = std::minmax(start.y, end.y);
    return left <= point.x && point.x <= right && top <= point.y && point.y <= bottom;
}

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

Point translate(const Point& point, const Point& offset)
{
    return {.x = add(point.x, offset.x), .y = add(point.y, offset.y)};
}

bool liesOn(const Point& point, Path path)
{
    if (path.size() == 1) {
        return point == path.front();
    }
    for (std::size_t index = 1; index < path.size(); ++index) {
        if (liesBetween(point, path[index - 1], path[index])) {
            return true;
        }
    }
    return false;
}

}
