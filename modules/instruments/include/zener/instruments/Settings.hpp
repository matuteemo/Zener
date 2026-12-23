#pragma once

#include <zener/contracts/Formats.hpp>

#include <stdexcept>

namespace zener::instruments {

class InvalidSettings : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

contracts::OscilloscopeSettings defaultOscilloscope();
contracts::MultimeterSettings defaultMultimeter();

void validate(const contracts::OscilloscopeSettings& settings);
void validate(const contracts::MultimeterSettings& settings);

}
