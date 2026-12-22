#include <QApplication>
#include <QDeadlineTimer>
#include <QOpenGLWidget>

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <string>

namespace {

using namespace std::chrono_literals;

void processEventsUntilValid(const QOpenGLWidget& canvas)
{
    const QDeadlineTimer deadline(5s);
    while (!canvas.isValid() && !deadline.hasExpired()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
}

}

TEST(QtDisplaySmokeTests, CanvasOnWaylandHasAnOpenGlContext)
{
    int argumentCount = 1;
    std::string program = "smoke";
    std::array arguments{program.data()};
    QApplication application(argumentCount, arguments.data());
    QOpenGLWidget canvas;

    canvas.show();
    processEventsUntilValid(canvas);

    EXPECT_EQ(QGuiApplication::platformName().toStdString(), "wayland");
    EXPECT_TRUE(canvas.isValid());
}
