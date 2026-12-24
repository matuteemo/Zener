#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/ui/ComponentLibraryPanel.hpp>
#include <zener/ui/HelpDialog.hpp>
#include <zener/ui/UiIcons.hpp>

#include <QDockWidget>
#include <QImage>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolBar>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <vector>

namespace {

using ::testing::HasSubstr;
using ::testing::NiceMock;
using zener::ui::ComponentLibraryPanel;
using zener::ui::HelpDialog;
using zener::ui::MainWindow;
using zener::ui::ToolbarIcon;
using zener::ui::toolbarIcon;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

constexpr int toolbarIconSampleSize = 24;

QImage renderToolbarIcon(ToolbarIcon kind)
{
    return toolbarIcon(kind).pixmap(toolbarIconSampleSize, toolbarIconSampleSize).toImage().convertToFormat(
        QImage::Format_ARGB32);
}

bool isBlank(const QImage& image)
{
    if (image.isNull()) {
        return true;
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0) {
                return false;
            }
        }
    }
    return true;
}

class MainWindowLayoutTests : public MainWindowFixture {
protected:
    void SetUp() override { ASSERT_NO_FATAL_FAILURE(open(session)); }

    void TearDown() override { window.reset(); }

    QAction* actionNamed(const QString& text) const
    {
        for (auto* action : window->findChildren<QAction*>()) {
            if (action->text() == text) {
                return action;
            }
        }
        return nullptr;
    }

    NiceMock<FakeSession> session;
};

TEST_F(MainWindowLayoutTests, HeaderHasNoComponentCategoryMenus)
{
    const auto menus = window->findChildren<QMenu*>();

    for (const auto* forbidden : {"Sources", "Passives", "Switches", "Semiconductors", "Instruments"}) {
        for (const auto* menu : menus) {
            EXPECT_NE(menu->title(), forbidden);
        }
    }
}

TEST_F(MainWindowLayoutTests, HeaderToolbarUsesIconOnlyButtonsWithTooltips)
{
    auto* toolBar = window->findChild<QToolBar*>("mainToolBar");
    ASSERT_NE(toolBar, nullptr);

    EXPECT_EQ(toolBar->toolButtonStyle(), Qt::ToolButtonIconOnly);
    for (const auto* name : {"Components", "Play", "Pause", "Stop", "Clear", "Help"}) {
        auto* action = actionNamed(name);
        ASSERT_NE(action, nullptr) << name;
        EXPECT_FALSE(action->icon().isNull()) << name;
        EXPECT_FALSE(action->toolTip().isEmpty()) << name;
    }
}

TEST_F(MainWindowLayoutTests, ToolbarIconsAreDistinctAndVisible)
{
    const std::vector kinds{ToolbarIcon::Library, ToolbarIcon::Play,  ToolbarIcon::Pause,
                            ToolbarIcon::Stop,    ToolbarIcon::Clear, ToolbarIcon::Help};

    std::vector<QImage> images;
    for (const auto kind : kinds) {
        const auto drawn = renderToolbarIcon(kind);
        EXPECT_FALSE(isBlank(drawn));
        for (const auto& previous : images) {
            EXPECT_NE(drawn, previous);
        }
        images.push_back(drawn);
    }
}

TEST_F(MainWindowLayoutTests, LibraryToggleReopensClosedPanel)
{
    auto* panel = window->findChild<ComponentLibraryPanel*>();
    ASSERT_NE(panel, nullptr);
    auto* toggle = actionNamed("Components");
    ASSERT_NE(toggle, nullptr);
    window->show();

    panel->close();
    const auto afterClose = panel->isVisible();
    toggle->trigger();

    EXPECT_FALSE(afterClose);
    EXPECT_TRUE(panel->isVisible());
}

TEST_F(MainWindowLayoutTests, RightSideHasNoGestureDockOnStartup)
{
    for (auto* dock : window->findChildren<QDockWidget*>()) {
        EXPECT_NE(dock->windowTitle(), "Mouse and keys");
        EXPECT_NE(window->dockWidgetArea(dock), Qt::RightDockWidgetArea);
    }
}

TEST_F(MainWindowLayoutTests, HelpButtonOpensNonModalWindowWithGestures)
{
    auto* helpAction = actionNamed("Help");
    ASSERT_NE(helpAction, nullptr);

    helpAction->trigger();

    auto* dialog = window->findChild<HelpDialog*>();
    ASSERT_NE(dialog, nullptr);
    EXPECT_TRUE(dialog->isVisible());
    EXPECT_FALSE(dialog->isModal());
    auto* text = dialog->findChild<QLabel*>();
    ASSERT_NE(text, nullptr);
    EXPECT_THAT(text->text().toStdString(), HasSubstr("Space"));
    EXPECT_THAT(text->text().toStdString(), HasSubstr("Delete"));
}

TEST_F(MainWindowLayoutTests, HelpButtonReusesSingleOpenWindow)
{
    auto* helpAction = actionNamed("Help");
    ASSERT_NE(helpAction, nullptr);

    helpAction->trigger();
    helpAction->trigger();

    const auto dialogs = window->findChildren<HelpDialog*>();
    EXPECT_EQ(dialogs.size(), 1);
}

TEST_F(MainWindowLayoutTests, LayoutStateSavesAndRestoresDockAreaAndVisibility)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    QSettings settings(tempDir.filePath("layout.ini"), QSettings::IniFormat);
    auto* panel = window->findChild<ComponentLibraryPanel*>();
    ASSERT_NE(panel, nullptr);
    window->show();
    window->addDockWidget(Qt::RightDockWidgetArea, panel);
    panel->close();

    window->saveLayoutState(settings);
    auto restored = std::make_unique<MainWindow>(session);
    restored->show();
    restored->restoreLayoutState(settings);

    auto* restoredPanel = restored->findChild<ComponentLibraryPanel*>();
    ASSERT_NE(restoredPanel, nullptr);
    EXPECT_EQ(restored->dockWidgetArea(restoredPanel), Qt::RightDockWidgetArea);
    EXPECT_FALSE(restoredPanel->isVisible());
}

TEST_F(MainWindowLayoutTests, MissingOrCorruptLayoutStateKeepsDefaultLayout)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    QSettings settings(tempDir.filePath("corrupt.ini"), QSettings::IniFormat);
    settings.setValue("layout/state", QByteArray("not-a-valid-qt-state"));
    window->show();

    window->restoreLayoutState(settings);

    auto* panel = window->findChild<ComponentLibraryPanel*>();
    ASSERT_NE(panel, nullptr);
    EXPECT_EQ(window->dockWidgetArea(panel), Qt::LeftDockWidgetArea);
    EXPECT_TRUE(panel->isVisible());
}

}
