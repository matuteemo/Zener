#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/TextComparison.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace zener::schematic {

void requireSchema(const contracts::Command& command);
void requireNewId(const contracts::Circuit& circuit, const std::string& id);
void requireReferenceFormat(const std::string& reference);

template <typename Element>
const Element* findElement(const std::vector<Element>& elements, const std::string& id)
{
    const auto found = std::ranges::find_if(
        elements, [&](const Element& element) { return contracts::equalIgnoringCase(element.id, id); });
    return found == elements.end() ? nullptr : &*found;
}

}
