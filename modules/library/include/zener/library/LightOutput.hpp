#pragma once

#include <zener/contracts/Formats.hpp>

namespace zener::library {

double brightness(const contracts::Light& light, double forwardCurrent);

}
