#include "Grid.hpp"

#include <cmath>
#include <cstdint>

namespace zener::ui {

namespace {

constexpr std::int64_t gridPitch = 2540000;

}

QPointF toScene(contracts::Point point)
{
    constexpr double pixelsPerNanometer = static_cast<double>(pixelsPerPitch) / static_cast<double>(gridPitch);
    return {static_cast<double>(point.x) * pixelsPerNanometer, static_cast<double>(point.y) * pixelsPerNanometer};
}

contracts::Point toCircuit(QPointF scenePoint)
{
    constexpr double nanometersPerPixel = static_cast<double>(gridPitch) / static_cast<double>(pixelsPerPitch);
    return {.x = std::llround(scenePoint.x() * nanometersPerPixel),
            .y = std::llround(scenePoint.y() * nanometersPerPixel)};
}

contracts::Point closestGridPoint(QPointF scenePoint)
{
    const auto steps = scenePoint / pixelsPerPitch;
    return {.x = std::llround(steps.x()) * gridPitch, .y = std::llround(steps.y()) * gridPitch};
}

void extendTo(contracts::Point target, std::vector<contracts::Point>& path)
{
    const auto last = path.back();
    if (last == target) {
        return;
    }
    if (last.x != target.x && last.y != target.y) {
        path.push_back({.x = target.x, .y = last.y});
    }
    path.push_back(target);
}

}
