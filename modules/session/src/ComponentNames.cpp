#include "ComponentNames.hpp"

#include <zener/contracts/Placeholders.hpp>

#include <optional>

namespace zener::session {

std::string sourceName(std::string_view text, const contracts::Component& component)
{
    return contracts::replacePlaceholders(text, [&](std::string_view name) {
        return name == "ref" ? std::optional{component.reference} : std::nullopt;
    });
}

}
