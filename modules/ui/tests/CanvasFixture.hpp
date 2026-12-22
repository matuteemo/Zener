#pragma once

#include <zener/ui/SchematicCanvas.hpp>

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace zener::ui::samples {

inline constexpr std::int64_t gridPitch = 2540000;

inline contracts::Point gridPoint(std::int64_t column, std::int64_t row)
{
    return {.x = column * gridPitch, .y = row * gridPitch};
}

class CanvasFixture : public ::testing::Test {
protected:
    void SetUp() override
    {
        canvas.resize(800, 600);
        QObject::connect(&canvas, &SchematicCanvas::commandReady,
                         [this](const contracts::Command& command) { commands.push_back(command); });
    }

    void moveTo(contracts::Point point)
    {
        sendMouse(QEvent::MouseMove, canvas.toView(point), Qt::NoButton);
    }

    void clickAt(QPointF position)
    {
        sendMouse(QEvent::MouseMove, position, Qt::NoButton);
        sendMouse(QEvent::MouseButtonPress, position, Qt::LeftButton);
        sendMouse(QEvent::MouseButtonRelease, position, Qt::LeftButton);
    }

    void click(contracts::Point point)
    {
        clickAt(canvas.toView(point));
    }

    void doubleClick(contracts::Point point)
    {
        click(point);
        sendMouse(QEvent::MouseButtonDblClick, canvas.toView(point), Qt::LeftButton);
        sendMouse(QEvent::MouseButtonRelease, canvas.toView(point), Qt::LeftButton);
    }

    void press(Qt::Key key)
    {
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    template <typename Kind>
    std::vector<Kind> emitted() const
    {
        std::vector<Kind> found;
        for (const auto& command : commands) {
            if (const auto* match = std::get_if<Kind>(&command)) {
                found.push_back(*match);
            }
        }
        return found;
    }

private:
    void sendMouse(QEvent::Type type, QPointF position, Qt::MouseButton button)
    {
        const auto held = type == QEvent::MouseButtonRelease ? Qt::MouseButtons{} : Qt::MouseButtons{button};
        QMouseEvent event(type, position, canvas.mapToGlobal(position), button, held, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
    }

    int argumentCount = 1;
    std::string program = "canvas";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    std::vector<contracts::Command> commands;
    SchematicCanvas canvas;
};

}
