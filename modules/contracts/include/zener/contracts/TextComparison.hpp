#pragma once

#include <string_view>

namespace zener::contracts {

bool equalIgnoringCase(std::string_view left, std::string_view right);

}
