#pragma once

#include <zener/contracts/IComponentResolver.hpp>

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace zener::library {

class ComponentLibrary final : public contracts::IComponentResolver {
public:
    explicit ComponentLibrary(const std::filesystem::path& directory);

    std::optional<contracts::ComponentDescriptor> resolve(std::string_view libraryId) const override;

private:
    void load(const std::filesystem::path& file);

    std::map<std::string, contracts::ComponentDescriptor, std::less<>> descriptors;
};

}
