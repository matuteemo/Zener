#include "OverloadText.hpp"

#include "EngineeringText.hpp"

#include <QStringList>

#include <cctype>

namespace zener::ui {

QString formatLimitName(std::string_view name)
{
    QString text;
    text.reserve(static_cast<qsizetype>(name.size()));
    bool first = true;
    for (const char ch : name) {
        if (ch == '_') {
            text.append(' ');
        } else if (first) {
            text.append(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
        } else {
            text.append(ch);
        }
        first = false;
    }
    return text;
}

QString unitOfQuantity(std::string_view quantity)
{
    if (quantity == "voltage") {
        return "V";
    }
    if (quantity == "current") {
        return "A";
    }
    if (quantity == "power") {
        return "W";
    }
    return {};
}

QString formatOverload(const session::Overload& overload)
{
    const auto unit = unitOfQuantity(overload.quantity);
    return formatLimitName(overload.name) + " maximum exceeded: " + engineeringText(overload.highest, unit) +
           " reached (max " + engineeringText(overload.maximum, unit) + ")";
}

QString formatComponentOverloads(const std::string& componentId, const std::vector<session::Overload>& overloads)
{
    QStringList lines;
    for (const auto& overload : overloads) {
        if (overload.componentId == componentId) {
            lines.append(formatOverload(overload));
        }
    }
    return lines.join('\n');
}

}
