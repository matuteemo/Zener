#include "EngineeringText.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace zener::ui {

namespace {

constexpr std::array prefixes{Prefix{1e9, "G"}, Prefix{1e6, "M"}, Prefix{1e3, "k"}, Prefix{1, ""},
                                Prefix{1e-3, "m"}, Prefix{1e-6, "µ"}, Prefix{1e-9, "n"}};
constexpr double roundsToOne = 0.99995;
constexpr double smallestShown = 1e-12;
constexpr int shownDigits = 4;

}

Prefix prefixOf(double magnitude)
{
    if (magnitude < smallestShown) {
        return {1, ""};
    }
    const auto found = std::ranges::find_if(
        prefixes, [magnitude](const Prefix& prefix) { return magnitude >= prefix.factor * roundsToOne; });
    return found == prefixes.end() ? prefixes.back() : *found;
}

QString engineeringText(double value, const QString& unit)
{
    const auto shown = std::abs(value) < smallestShown ? 0 : value;
    const auto [factor, symbol] = prefixOf(std::abs(shown));
    return QString::number(shown / factor, 'g', shownDigits) + " " + symbol + unit;
}

}
