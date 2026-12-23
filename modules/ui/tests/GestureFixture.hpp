#pragma once

#include "CanvasFixture.hpp"

#include <QImage>
#include <QPainter>
#include <QWheelEvent>

namespace zener::ui::samples {

class GestureFixture : public CanvasFixture {
protected:
    static constexpr int wheelStep = 120;

    void controlClickAt(QPointF position)
    {
        send(QEvent::MouseButtonPress, position, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier);
        send(QEvent::MouseButtonRelease, position, Qt::LeftButton, Qt::NoButton, Qt::ControlModifier);
    }

    void startDrag(QPointF from, QPointF to, Qt::MouseButton button = Qt::LeftButton,
                   Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        send(QEvent::MouseButtonPress, from, button, button, modifiers);
        send(QEvent::MouseMove, (from + to) / 2, Qt::NoButton, button, modifiers);
        send(QEvent::MouseMove, to, Qt::NoButton, button, modifiers);
    }

    void drag(QPointF from, QPointF to, Qt::MouseButton button = Qt::LeftButton,
              Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        startDrag(from, to, button, modifiers);
        releaseAt(to, button, modifiers);
    }

    void releaseAt(QPointF position, Qt::MouseButton button = Qt::LeftButton,
                   Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        send(QEvent::MouseButtonRelease, position, button, Qt::NoButton, modifiers);
    }

    void turnWheel(QPointF position, int steps)
    {
        QWheelEvent event(position, canvas.mapToGlobal(position), QPoint(), QPoint(0, steps * wheelStep),
                          Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    QImage image() const
    {
        QImage drawn(canvas.size(), QImage::Format_RGB32);
        QPainter painter(&drawn);
        canvas.draw(painter);
        return drawn;
    }

private:
    void send(QEvent::Type type, QPointF position, Qt::MouseButton button, Qt::MouseButtons held,
              Qt::KeyboardModifiers modifiers)
    {
        QMouseEvent event(type, position, canvas.mapToGlobal(position), button, held, modifiers);
        QCoreApplication::sendEvent(&canvas, &event);
    }
};

}
