#include "Checks.hpp"

#include <zener/contracts/InvalidFormat.hpp>
#include <zener/schematic/InvalidCircuit.hpp>

#include <string_view>

namespace zener::schematic {

namespace {

constexpr std::string_view letters{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"};
constexpr std::string_view lettersAndDigits{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};

}

void requireSchema(const contracts::Command& command)
{
    try {
        contracts::toJson(command);
    } catch (const contracts::InvalidFormat& error) {
        throw InvalidCircuit(error.what());
    }
}

void requireNewId(const contracts::Circuit& circuit, const std::string& id)
{
    if (findElement(circuit.components, id) != nullptr || findElement(circuit.wires, id) != nullptr ||
        (circuit.probes && findElement(*circuit.probes, id) != nullptr)) {
        throw InvalidCircuit("the identifier '" + id + "' is repeated");
    }
}

void requireReferenceFormat(const std::string& reference)
{
    if (reference.empty() || letters.find(reference.front()) == std::string_view::npos ||
        reference.find_first_not_of(lettersAndDigits) != std::string::npos) {
        throw InvalidCircuit("the reference '" + reference + "' must be a letter followed by letters or digits");
    }
}

}
