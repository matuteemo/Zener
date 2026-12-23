#pragma once

#include <QString>

namespace zener::ui {

struct Prefix {
    double factor;
    const char* symbol;
};

Prefix prefixOf(double magnitude);
QString engineeringText(double value, const QString& unit);

}
