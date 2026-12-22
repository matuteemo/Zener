#pragma once

#include <zener/contracts/Formats.hpp>

#include <optional>
#include <string_view>

namespace zener::contracts {

class IComponentResolver {
public:
    virtual ~IComponentResolver() = default;

    virtual std::optional<ComponentDescriptor> resolve(std::string_view libraryId) const = 0;
};

}
