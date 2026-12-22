#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace zener::contracts {

using PlaceholderValue = std::function<std::optional<std::string>(std::string_view name)>;

std::string replacePlaceholders(std::string_view text, const PlaceholderValue& valueOf);

}
