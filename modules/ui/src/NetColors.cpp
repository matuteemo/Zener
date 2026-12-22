#include "NetColors.hpp"

#include <array>
#include <cmath>
#include <set>

namespace zener::ui {

namespace {

constexpr QColor groundColor(0x5a, 0x61, 0x6b);
constexpr std::array netColors{QColor(0x3b, 0x6e, 0xa5), QColor(0xb4, 0x53, 0x3c), QColor(0x5b, 0x8c, 0x3e),
                               QColor(0x7b, 0x52, 0x91), QColor(0xb8, 0x86, 0x2b), QColor(0x2f, 0x85, 0x83),
                               QColor(0xb0, 0x60, 0x7f), QColor(0x7a, 0x5c, 0x43)};

double spread(std::size_t index, double step, double from, double to)
{
    return from + (to - from) * std::fmod(static_cast<double>(index) * step, 1.0);
}

QColor computedColor(std::size_t index)
{
    const auto hue = spread(index, 0.8191725134, 0, 1);
    const auto saturation = spread(index, 0.6710436067, 0.45, 0.9);
    const auto value = spread(index, 0.5497004779, 0.4, 0.75);
    return QColor::fromHsvF(static_cast<float>(hue), static_cast<float>(saturation), static_cast<float>(value));
}

class UnusedColors {
public:
    QColor next()
    {
        auto color = colorAt(position++);
        while (!used.insert(color.rgb()).second) {
            color = colorAt(position++);
        }
        return color;
    }

private:
    static QColor colorAt(std::size_t index)
    {
        return index < netColors.size() ? netColors[index] : computedColor(index);
    }

    std::size_t position = 0;
    std::set<QRgb> used{groundColor.rgb()};
};

}

std::map<std::size_t, QColor> colorsOfNets(const contracts::Circuit& circuit, const contracts::CircuitNets& nets)
{
    std::map<std::size_t, QColor> colors;
    for (std::size_t index = 0; index < circuit.components.size(); ++index) {
        if (circuit.components[index].library_id == "ground") {
            for (const auto net : nets.componentPins.at(index)) {
                colors.emplace(net, groundColor);
            }
        }
    }
    UnusedColors unused;
    const auto assign = [&colors, &unused](std::size_t net) {
        if (!colors.contains(net)) {
            colors.emplace(net, unused.next());
        }
    };
    for (const auto& pins : nets.componentPins) {
        for (const auto net : pins) {
            assign(net);
        }
    }
    for (const auto net : nets.wires) {
        assign(net);
    }
    return colors;
}

}
