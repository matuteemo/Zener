#pragma once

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

}
