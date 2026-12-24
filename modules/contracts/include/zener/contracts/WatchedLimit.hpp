#pragma once

#include <cstddef>
#include <string>

namespace zener::contracts {

struct WatchedLimit {
    std::string componentId{};
    std::string name{};
    std::string quantity{};
    std::string signal{};
    std::string reference{};
    double maximum{};
    bool eitherSign{};

    bool operator==(const WatchedLimit&) const = default;
};

struct LimitExcess {
    std::size_t limit{};
    double time{};
    double value{};

    bool operator==(const LimitExcess&) const = default;
};

}
