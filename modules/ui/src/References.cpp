#include "References.hpp"

#include <QString>

#include <algorithm>

namespace zener::ui {

namespace {

QString prefixOf(std::string_view libraryId)
{
    if (libraryId == "resistor") {
        return "R";
    }
    if (libraryId == "led") {
        return "D";
    }
    if (libraryId == "switch") {
        return "S";
    }
    if (libraryId == "dc_source") {
        return "V";
    }
    if (libraryId == "ground") {
        return "GND";
    }
    return "X";
}

bool isUsed(const QString& reference, const contracts::Circuit& circuit)
{
    return std::ranges::any_of(circuit.components, [&reference](const contracts::Component& component) {
        return reference.compare(QString::fromStdString(component.reference), Qt::CaseInsensitive) == 0;
    });
}

}

std::string firstFreeReference(std::string_view libraryId, const contracts::Circuit& circuit)
{
    const auto prefix = prefixOf(libraryId);
    int number = 1;
    while (isUsed(prefix + QString::number(number), circuit)) {
        ++number;
    }
    return (prefix + QString::number(number)).toStdString();
}

}
