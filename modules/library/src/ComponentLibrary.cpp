#include <zener/library/ComponentLibrary.hpp>

#include "DescriptorValidation.hpp"

#include <zener/contracts/InvalidFormat.hpp>

#include <fstream>
#include <iterator>
#include <string>
#include <utility>

namespace zener::library {

namespace {

contracts::ComponentDescriptor readDescriptor(const std::filesystem::path& file)
{
    std::ifstream stream{file};
    const std::string text{std::istreambuf_iterator<char>{stream}, std::istreambuf_iterator<char>{}};
    auto descriptor = contracts::readComponentDescriptor(text);
    validate(descriptor);
    return descriptor;
}

}

ComponentLibrary::ComponentLibrary(const std::filesystem::path& directory)
{
    for (const auto& entry : std::filesystem::directory_iterator{directory}) {
        if (entry.is_regular_file() && entry.path().extension() == ".json") {
            load(entry.path());
        }
    }
}

std::optional<contracts::ComponentDescriptor> ComponentLibrary::resolve(std::string_view libraryId) const
{
    const auto found = descriptors.find(libraryId);
    return found == descriptors.end() ? std::nullopt : std::optional{found->second};
}

void ComponentLibrary::load(const std::filesystem::path& file)
{
    try {
        auto descriptor = readDescriptor(file);
        const auto id = descriptor.id;
        if (!descriptors.emplace(id, std::move(descriptor)).second) {
            throw contracts::InvalidFormat("component '" + id + "' is repeated");
        }
    } catch (const contracts::InvalidFormat& error) {
        throw contracts::InvalidFormat(file.string() + ": " + error.what());
    }
}

}
