#pragma once

#include <zener/ui/MainWindow.hpp>
#include <zener/ui/SchematicCanvas.hpp>
#include <zener/ui/SignalPlot.hpp>

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QStringList>

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <string>

namespace zener::ui::samples {

class MainWindowFixture : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "window";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void open(session::ISession& session)
    {
        window = std::make_unique<MainWindow>(session);
        attachWindow();
    }

    void open(session::ISession& session, const contracts::IComponentResolver& library)
    {
        window = std::make_unique<MainWindow>(session, library);
        attachWindow();
    }

    void attachWindow()
    {
        window->resize(1200, 750);
        canvas = window->findChild<SchematicCanvas*>();
        plot = window->findChild<SignalPlot*>();
        selector = window->findChild<QComboBox*>();
        ASSERT_NE(canvas, nullptr);
        ASSERT_NE(plot, nullptr);
        ASSERT_NE(selector, nullptr);
    }

    void trigger(const QString& text)
    {
        for (auto* action : window->findChildren<QAction*>()) {
            if (action->text() == text) {
                EXPECT_TRUE(action->isEnabled()) << text.toStdString();
                action->trigger();
                return;
            }
        }
        ADD_FAILURE() << "no action " << text.toStdString();
    }

    void choose(const QString& signal)
    {
        const int index = selector->findText(signal);
        ASSERT_GE(index, 0) << signal.toStdString() << " is not in " << choices().join("; ").toStdString();
        selector->setFocus();
        selector->setCurrentIndex(index);
        emit selector->activated(index);
    }

    QStringList choices() const
    {
        QStringList texts;
        for (int index = 0; index < selector->count(); ++index) {
            texts.append(selector->itemText(index));
        }
        return texts;
    }

    void click(contracts::Point point)
    {
        const auto position = canvas->toView(point);
        send(QEvent::MouseMove, position, Qt::NoButton, Qt::NoButton);
        send(QEvent::MouseButtonPress, position, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, position, Qt::LeftButton, Qt::NoButton);
    }

    void pressOnTheFocusedWidget(Qt::Key key)
    {
        auto* focused = window->focusWidget();
        ASSERT_NE(focused, nullptr);
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
        QCoreApplication::sendEvent(focused, &event);
    }

    std::unique_ptr<MainWindow> window;
    SchematicCanvas* canvas{nullptr};
    SignalPlot* plot{nullptr};
    QComboBox* selector{nullptr};

private:
    void send(QEvent::Type type, QPointF position, Qt::MouseButton button, Qt::MouseButtons held)
    {
        QMouseEvent event(type, position, canvas->mapToGlobal(position), button, held, Qt::NoModifier);
        QCoreApplication::sendEvent(canvas, &event);
    }
};

}
