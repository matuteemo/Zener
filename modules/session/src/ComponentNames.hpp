#pragma once

#include <zener/contracts/Formats.hpp>

#include <string>
#include <string_view>

namespace zener::session {

std::string sourceName(std::string_view text, const contracts::Component& component);

}
