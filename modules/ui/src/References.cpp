#include "References.hpp"

#include "Symbols.hpp"

#include <QString>

#include <algorithm>

namespace zener::ui {

namespace {

bool isUsed(const QString& reference, const contracts::Circuit& circuit)
{
    return std::ranges::any_of(circuit.components, [&reference](const contracts::Component& component) {
        return reference.compare(QString::fromStdString(component.reference), Qt::CaseInsensitive) == 0;
    });
}

}

std::string firstFreeReference(std::string_view libraryId, const contracts::Circuit& circuit)
{
    const auto& prefix = symbolOf(libraryId).referencePrefix;
    int number = 1;
    while (isUsed(prefix + QString::number(number), circuit)) {
        ++number;
    }
    return (prefix + QString::number(number)).toStdString();
}

}
