#pragma once

#include <zener/contracts/ISimulator.hpp>

#include <optional>

namespace zener::calc {

class LowPass {
public:
    explicit LowPass(double cutoffHertz);

    contracts::Sample filter(contracts::Sample sample);

private:
    double timeConstant;
    std::optional<contracts::Sample> previousInput{};
    double output{0.0};
};

}
