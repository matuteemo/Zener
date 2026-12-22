#include <zener/contracts/Placeholders.hpp>

#include <zener/contracts/InvalidFormat.hpp>

#include <cstddef>

namespace zener::contracts {

std::string replacePlaceholders(std::string_view text, const PlaceholderValue& valueOf)
{
    std::string replaced;
    for (auto open = text.find('{'); open != std::string_view::npos; open = text.find('{')) {
        const std::size_t close = text.find('}', open);
        if (close == std::string_view::npos) {
            throw InvalidFormat("'" + std::string{text.substr(open)} + "' has no closing brace");
        }
        const auto name = text.substr(open + 1, close - open - 1);
        const auto value = valueOf(name);
        if (!value) {
            throw InvalidFormat("placeholder '" + std::string{name} + "' has no value");
        }
        replaced.append(text.substr(0, open)).append(*value);
        text.remove_prefix(close + 1);
    }
    return replaced.append(text);
}

}
