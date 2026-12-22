#include <QApplication>
#include <QWidget>

#include <gtest/gtest.h>

#include <array>
#include <string>

TEST(QtSmokeTests, WindowWithoutDisplayIsShownByThePinnedVersion)
{
    int argumentCount = 1;
    std::string program = "smoke";
    std::array arguments{program.data()};
    QApplication application(argumentCount, arguments.data());
    QWidget window;

    window.show();

    EXPECT_STREQ(qVersion(), "6.11.2");
    EXPECT_EQ(QGuiApplication::platformName().toStdString(), "offscreen");
    EXPECT_TRUE(window.isVisible());
}
