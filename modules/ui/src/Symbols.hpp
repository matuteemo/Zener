#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>

#include <cstdint>
#include <string_view>
#include <vector>

class QPainter;

namespace zener::ui {

struct SymbolState {
    bool closed{};
    double brightness{};
    double wiperPosition{0.5};
};

struct Lead {
    QPointF pin;
    QPointF end;
};

struct Symbol {
    QString referencePrefix;
    std::vector<Lead> leads;
    QRectF body;
    void (*drawBody)(QPainter& painter, const SymbolState& state);
    bool uprightBody{};
};

const Symbol& symbolOf(std::string_view libraryId);
QRectF turnedBody(const Symbol& symbol, std::int64_t rotation);
void drawSymbolBody(QPainter& painter, const Symbol& symbol, QPointF center, std::int64_t rotation,
                    const SymbolState& state = {});

}
