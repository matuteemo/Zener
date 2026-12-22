#pragma once

#include <zener/contracts/Formats.hpp>

#include <string>
#include <string_view>

namespace zener::ui {

std::string firstFreeReference(std::string_view libraryId, const contracts::Circuit& circuit);

}
