#pragma once

#include <stdexcept>

namespace zener::contracts {

class InvalidFormat : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}
