#include <zener/library/LightOutput.hpp>

#include <algorithm>

namespace zener::library {

double brightness(const contracts::Light& light, double forwardCurrent)
{
    return std::clamp(forwardCurrent / light.nominal_current, 0.0, 1.0);
}

}
