#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>

#include <cstdint>
#include <string_view>
#include <vector>

class QPainter;

namespace zener::ui {

std::vector<QPointF> pinsOfSymbol(std::string_view libraryId);
double bodyHalfLength(std::string_view libraryId);
QRectF bodyArea(std::string_view libraryId);
struct SymbolState {
    bool closed{};
    double brightness{};
};

void drawSymbolBody(QPainter& painter, std::string_view libraryId, QPointF center, std::int64_t rotation,
                    SymbolState state = {});
void drawReference(QPainter& painter, std::string_view libraryId, QPointF center, std::int64_t rotation,
                   const QString& reference);

}
