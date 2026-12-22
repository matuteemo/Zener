#pragma once

#include <stdexcept>

namespace zener::schematic {

class InvalidCircuit : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}
