#include "Symbols.hpp"

#include "Grid.hpp"

#include <QPainter>
#include <QPolygonF>

namespace zener::ui {

namespace {

constexpr double pinDistance = 2.0 * pixelsPerPitch;

void drawResistor(QPainter& painter)
{
    painter.drawRect(QRectF(-20, -7, 40, 14));
}

void drawLed(QPainter& painter)
{
    painter.drawPolygon(QPolygonF{{-10, -10}, {-10, 10}, {10, 0}});
    painter.drawLine(QPointF(10, -10), QPointF(10, 10));
    for (const double start : {-8.0, 6.0}) {
        const QPointF tip(start + 8, -23);
        painter.drawLine(QPointF(start, -13), tip);
        painter.drawPolyline(QPolygonF{tip + QPointF(-5, 1), tip, tip + QPointF(-1, 5)});
    }
}

void drawSwitch(QPainter& painter)
{
    painter.drawLine(QPointF(-14, 0), QPointF(12, -13));
    painter.drawEllipse(QPointF(-16, 0), 3, 3);
    painter.drawEllipse(QPointF(16, 0), 3, 3);
}

void drawSource(QPainter& painter)
{
    painter.drawEllipse(QPointF(0, 0), 20, 20);
    painter.drawLine(QPointF(-5, -9), QPointF(5, -9));
    painter.drawLine(QPointF(0, -14), QPointF(0, -4));
    painter.drawLine(QPointF(-5, 9), QPointF(5, 9));
}

void drawGround(QPainter& painter)
{
    painter.drawLine(QPointF(0, 2), QPointF(0, 10));
    painter.drawLine(QPointF(-12, 10), QPointF(12, 10));
    painter.drawLine(QPointF(-8, 15), QPointF(8, 15));
    painter.drawLine(QPointF(-4, 20), QPointF(4, 20));
}

bool isVertical(std::string_view libraryId, std::int64_t rotation)
{
    return (libraryId == "dc_source") != (rotation % 180 != 0);
}

}

std::vector<QPointF> pinsOfSymbol(std::string_view libraryId)
{
    if (libraryId == "ground") {
        return {{0, 0}};
    }
    if (libraryId == "dc_source") {
        return {{0, -pinDistance}, {0, pinDistance}};
    }
    return {{-pinDistance, 0}, {pinDistance, 0}};
}

double bodyHalfLength(std::string_view libraryId)
{
    if (libraryId == "led") {
        return 10;
    }
    return libraryId == "switch" ? 19 : 20;
}

QRectF bodyArea(std::string_view libraryId)
{
    if (libraryId == "led") {
        return {-10, -24, 25, 35};
    }
    if (libraryId == "switch") {
        return {-19, -16, 38, 22};
    }
    if (libraryId == "dc_source") {
        return {-20, -20, 40, 40};
    }
    if (libraryId == "ground") {
        return {-12, 8, 24, 14};
    }
    return {-20, -10, 40, 20};
}

void drawSymbolBody(QPainter& painter, std::string_view libraryId, QPointF center, std::int64_t rotation)
{
    painter.save();
    painter.translate(center);
    painter.rotate(static_cast<double>(rotation));
    if (libraryId == "led") {
        drawLed(painter);
    } else if (libraryId == "switch") {
        drawSwitch(painter);
    } else if (libraryId == "dc_source") {
        drawSource(painter);
    } else if (libraryId == "ground") {
        drawGround(painter);
    } else {
        drawResistor(painter);
    }
    painter.restore();
}

void drawReference(QPainter& painter, std::string_view libraryId, QPointF center, std::int64_t rotation,
                   const QString& reference)
{
    if (libraryId == "ground" || isVertical(libraryId, rotation)) {
        painter.drawText(QRectF(center.x() + 26, center.y() - 10, 80, 20), Qt::AlignLeft | Qt::AlignVCenter,
                         reference);
    } else {
        painter.drawText(QRectF(center.x() - 40, center.y() + 12, 80, 20), Qt::AlignHCenter | Qt::AlignTop,
                         reference);
    }
}

}
