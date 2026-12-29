#include <zener/ui/UiIcons.hpp>

#include "Symbols.hpp"

#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>

namespace zener::ui {

namespace {

constexpr int iconCanvasSize = 32;
constexpr double symbolMargin = 3.0;
constexpr double strokeWidth = 2.2;
constexpr QColor inkColor(0x2f, 0x34, 0x3b);
constexpr QColor playColor(0x3f, 0x7a, 0x5a);
constexpr QColor stopColor(0xb4, 0x53, 0x3c);
constexpr QColor voltageProbeColor(0x4a, 0x76, 0xa8);
constexpr QColor currentProbeColor(0xb8, 0x76, 0x3e);

QPen roundPen(const QColor& color, double width = strokeWidth, bool cosmetic = false)
{
    QPen pen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    pen.setCosmetic(cosmetic);
    return pen;
}

QRectF boundsOf(const Symbol& symbol)
{
    auto bounds = symbol.body;
    for (const auto& lead : symbol.leads) {
        bounds = bounds.united(QRectF(lead.pin, QSizeF(0, 0))).united(QRectF(lead.end, QSizeF(0, 0)));
    }
    return bounds;
}

void drawNewProjectIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(QPolygonF{{7, 5}, {19, 5}, {25, 11}, {25, 27}, {7, 27}});
    painter.drawLine(QPointF(19, 5), QPointF(19, 11));
    painter.drawLine(QPointF(19, 11), QPointF(25, 11));
    painter.drawLine(QPointF(16, 15), QPointF(16, 23));
    painter.drawLine(QPointF(12, 19), QPointF(20, 19));
}

void drawOpenProjectIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(QPolygonF{{4, 8}, {13, 8}, {16, 11}, {27, 11}, {27, 25}, {4, 25}});
    painter.drawLine(QPointF(4, 14), QPointF(27, 14));
}

void drawSaveProjectIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(QPolygonF{{5, 5}, {23, 5}, {27, 9}, {27, 27}, {5, 27}});
    painter.drawRect(QRectF(10, 5, 10, 8));
    painter.drawRect(QRectF(9, 17, 14, 10));
}

void drawSaveProjectAsIcon(QPainter& painter)
{
    drawSaveProjectIcon(painter);
    painter.setPen(roundPen(voltageProbeColor, 2.2));
    painter.drawLine(QPointF(18, 25), QPointF(26, 17));
    painter.drawLine(QPointF(23, 17), QPointF(26, 20));
}

void drawUndoIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(QRectF(8, 11, 18, 15), 0, 180 * 16);
    painter.drawLine(QPointF(8, 11), QPointF(14, 7));
    painter.drawLine(QPointF(8, 11), QPointF(14, 15));
}

void drawRedoIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(QRectF(6, 11, 18, 15), 0, 180 * 16);
    painter.drawLine(QPointF(24, 11), QPointF(18, 7));
    painter.drawLine(QPointF(24, 11), QPointF(18, 15));
}

void drawLibraryIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(4, 5, 24, 22), 3, 3);
    painter.drawLine(QPointF(12, 5), QPointF(12, 27));
    painter.drawLine(QPointF(16, 11), QPointF(24, 11));
    painter.drawLine(QPointF(16, 16), QPointF(24, 16));
    painter.drawLine(QPointF(16, 21), QPointF(24, 21));
}

void drawPlayIcon(QPainter& painter)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(playColor);
    painter.drawPolygon(QPolygonF{{9, 6}, {25, 16}, {9, 26}});
}

void drawPauseIcon(QPainter& painter)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(inkColor);
    painter.drawRoundedRect(QRectF(8, 6, 6, 20), 1.5, 1.5);
    painter.drawRoundedRect(QRectF(18, 6, 6, 20), 1.5, 1.5);
}

void drawStopIcon(QPainter& painter)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(stopColor);
    painter.drawRoundedRect(QRectF(7, 7, 18, 18), 2.5, 2.5);
}

void drawVoltageProbeIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor, 2.0));
    painter.drawLine(QPointF(6, 26), QPointF(13, 19));
    painter.setPen(roundPen(inkColor, 1.8));
    painter.setBrush(voltageProbeColor);
    painter.drawPolygon(QPolygonF{{11, 17}, {21, 7}, {25, 11}, {15, 21}});
    painter.setPen(Qt::NoPen);
    painter.setBrush(inkColor);
    painter.drawEllipse(QPointF(6, 26), 2.2, 2.2);
}

void drawCurrentProbeIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor, 2.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(QRectF(6, 6, 20, 20), 40 * 16, 280 * 16);
    painter.setPen(roundPen(currentProbeColor, 2.2));
    painter.drawLine(QPointF(9, 16), QPointF(23, 16));
    painter.setPen(Qt::NoPen);
    painter.setBrush(currentProbeColor);
    painter.drawPolygon(QPolygonF{{26, 16}, {19, 11}, {19, 21}});
}

void drawClearIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawLine(QPointF(7, 9), QPointF(25, 9));
    painter.drawLine(QPointF(12, 6), QPointF(20, 6));
    painter.drawRoundedRect(QRectF(9, 9, 14, 18), 2, 2);
    painter.drawLine(QPointF(13, 14), QPointF(19, 22));
    painter.drawLine(QPointF(19, 14), QPointF(13, 22));
}

void drawHelpIcon(QPainter& painter)
{
    painter.setPen(roundPen(inkColor));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(4, 4, 24, 24));
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(17);
    painter.setFont(font);
    painter.drawText(QRectF(4, 4, 24, 24), Qt::AlignCenter, "?");
}

}

QIcon toolbarIcon(ToolbarIcon kind)
{
    QPixmap pixmap(iconCanvasSize, iconCanvasSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    switch (kind) {
    case ToolbarIcon::NewProject:
        drawNewProjectIcon(painter);
        break;
    case ToolbarIcon::OpenProject:
        drawOpenProjectIcon(painter);
        break;
    case ToolbarIcon::SaveProject:
        drawSaveProjectIcon(painter);
        break;
    case ToolbarIcon::SaveProjectAs:
        drawSaveProjectAsIcon(painter);
        break;
    case ToolbarIcon::Undo:
        drawUndoIcon(painter);
        break;
    case ToolbarIcon::Redo:
        drawRedoIcon(painter);
        break;
    case ToolbarIcon::Library:
        drawLibraryIcon(painter);
        break;
    case ToolbarIcon::Play:
        drawPlayIcon(painter);
        break;
    case ToolbarIcon::Pause:
        drawPauseIcon(painter);
        break;
    case ToolbarIcon::Stop:
        drawStopIcon(painter);
        break;
    case ToolbarIcon::VoltageProbe:
        drawVoltageProbeIcon(painter);
        break;
    case ToolbarIcon::CurrentProbe:
        drawCurrentProbeIcon(painter);
        break;
    case ToolbarIcon::Clear:
        drawClearIcon(painter);
        break;
    case ToolbarIcon::Help:
        drawHelpIcon(painter);
        break;
    }
    return QIcon(pixmap);
}

QIcon componentIcon(std::string_view libraryId)
{
    QPixmap pixmap(iconCanvasSize, iconCanvasSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto& symbol = symbolOf(libraryId);
    const auto bounds = boundsOf(symbol);
    const auto available = static_cast<double>(iconCanvasSize) - 2.0 * symbolMargin;
    const auto width = std::max(bounds.width(), 1.0);
    const auto height = std::max(bounds.height(), 1.0);
    const auto scale = std::min(available / width, available / height);
    painter.translate(iconCanvasSize / 2.0, iconCanvasSize / 2.0);
    painter.scale(scale, scale);
    painter.translate(-bounds.center());
    painter.setPen(roundPen(inkColor, 1.8, true));
    painter.setBrush(Qt::NoBrush);
    for (const auto& lead : symbol.leads) {
        if (lead.pin != lead.end) {
            painter.drawLine(lead.pin, lead.end);
        }
    }
    drawSymbolBody(painter, symbol, {0, 0}, 0);
    return QIcon(pixmap);
}

}
