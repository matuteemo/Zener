#pragma once

#include <cstdlib>
#include <optional>
#include <string>
#include <utility>

namespace zener::sim::test {

class EnvironmentOverride {
public:
    EnvironmentOverride(std::string variable, const std::string& value) : name(std::move(variable))
    {
        if (const char* current = std::getenv(name.c_str())) {
            previous = current;
        }
        setenv(name.c_str(), value.c_str(), 1);
    }

    EnvironmentOverride(const EnvironmentOverride&) = delete;
    EnvironmentOverride& operator=(const EnvironmentOverride&) = delete;

    ~EnvironmentOverride()
    {
        if (previous) {
            setenv(name.c_str(), previous->c_str(), 1);
        } else {
            unsetenv(name.c_str());
        }
    }

private:
    std::string name;
    std::optional<std::string> previous;
};

}
