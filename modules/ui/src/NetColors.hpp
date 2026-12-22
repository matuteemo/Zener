#pragma once

#include <zener/contracts/CircuitNets.hpp>
#include <zener/contracts/Formats.hpp>

#include <QColor>

#include <cstddef>
#include <map>

namespace zener::ui {

std::map<std::size_t, QColor> colorsOfNets(const contracts::Circuit& circuit, const contracts::CircuitNets& nets);

}
