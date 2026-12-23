#pragma once

#include <zener/schematic/InvalidCircuit.hpp>

namespace zener::schematic {

class UnknownElement : public InvalidCircuit {
public:
    using InvalidCircuit::InvalidCircuit;
};

}
