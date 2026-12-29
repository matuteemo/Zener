#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/ui/HelpDialog.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using zener::contracts::Command;
using zener::contracts::NewProject;
using zener::contracts::OpenProject;
using zener::contracts::Redo;
using zener::contracts::SaveProject;
using zener::contracts::SimulationState;
using zener::contracts::Undo;
using zener::session::CommandResult;
using zener::session::ProjectView;
using zener::ui::HelpDialog;
using zener::ui::MainWindow;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

class MainWindowProjectTests : public MainWindowFixture {
protected:
    void SetUp() override
    {
        ASSERT_TRUE(tempDir.isValid());
        ASSERT_NO_FATAL_FAILURE(open(session));
    }

    void TearDown() override
    {
        for (const auto& path : lockedParents) {
            std::error_code ignored;
            std::filesystem::permissions(path, std::filesystem::perms::owner_all, std::filesystem::perm_options::add,
                                         ignored);
        }
        window.reset();
    }

    QAction* actionNamed(const QString& text) const
    {
        for (auto* action : window->findChildren<QAction*>()) {
            if (action->text() == text) {
                return action;
            }
        }
        return nullptr;
    }

    QMenu* recentMenu() const { return window->findChild<QMenu*>("recentProjectsMenu"); }

    QString makeProjectFolder(const QString& name)
    {
        const auto folder = QDir(tempDir.path()).filePath(name);
        QDir().mkpath(folder);
        return folder;
    }

    void enableOpenEcho()
    {
        ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
            session.executed.push_back(command);
            if (const auto* open = std::get_if<OpenProject>(&command); open != nullptr) {
                session.setProject({.path = open->path});
            }
            return CommandResult{};
        });
    }

    void clickMessageBoxButton(QMessageBox::StandardButton standard, bool* shown = nullptr)
    {
        QTimer::singleShot(0, window.get(), [standard, shown] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            ASSERT_NE(box, nullptr);
            if (shown != nullptr) {
                *shown = true;
            }
            auto* button = box->button(standard);
            ASSERT_NE(button, nullptr);
            button->click();
        });
    }

    void clickMessageBoxText(const QString& text, QString* capturedMessage = nullptr)
    {
        QTimer::singleShot(0, window.get(), [text, capturedMessage] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            ASSERT_NE(box, nullptr);
            if (capturedMessage != nullptr) {
                *capturedMessage = box->text() + "\n" + box->informativeText();
            }
            for (auto* button : box->buttons()) {
                if (button->text().remove('&') == text) {
                    button->click();
                    return;
                }
            }
            box->reject();
            ADD_FAILURE() << "no button " << text.toStdString();
        });
    }

    void choosePathInFileDialog(const QString& directory, const QString& name)
    {
        QTimer::singleShot(0, window.get(), [directory, name] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            ASSERT_NE(dialog, nullptr);
            dialog->setDirectory(directory);
            if (auto* edit = dialog->findChild<QLineEdit*>("fileNameEdit"); edit != nullptr) {
                edit->setText(name);
            } else {
                dialog->selectFile(QDir(directory).filePath(name));
            }
            static_cast<QDialog*>(dialog)->accept();
        });
    }

    void openFolderThroughDialog(const QString& folder)
    {
        QTimer::singleShot(0, window.get(), [folder] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            ASSERT_NE(dialog, nullptr);
            dialog->selectFile(folder);
            static_cast<QDialog*>(dialog)->accept();
        });
        trigger("Open");
    }

    QStringList recentPaths(const QMenu& menu) const
    {
        QStringList paths;
        for (const auto* action : menu.actions()) {
            const auto stored = action->data().toString();
            if (!stored.isEmpty()) {
                paths.append(stored);
            }
        }
        return paths;
    }

    std::filesystem::path lockParentDirectory(const QString& parent)
    {
        const std::filesystem::path path = parent.toStdString();
        std::filesystem::permissions(path, std::filesystem::perms::owner_all, std::filesystem::perm_options::remove);
        lockedParents.push_back(path);
        return path;
    }

    QTemporaryDir tempDir;
    std::vector<std::filesystem::path> lockedParents;
    NiceMock<FakeSession> session;
};

class ActiveSimulationProjectTests : public MainWindowProjectTests,
                                     public ::testing::WithParamInterface<SimulationState> {};

TEST_F(MainWindowProjectTests, ProjectAndHistoryActionsHaveIconsTooltipsAndStandardShortcuts)
{
    const std::vector<std::pair<QString, QKeySequence::StandardKey>> expected{
        {"New", QKeySequence::New},   {"Open", QKeySequence::Open},
        {"Save", QKeySequence::Save}, {"Save as", QKeySequence::SaveAs},
        {"Undo", QKeySequence::Undo}, {"Redo", QKeySequence::Redo},
    };

    for (const auto& [name, shortcut] : expected) {
        auto* action = actionNamed(name);
        ASSERT_NE(action, nullptr) << name.toStdString();
        EXPECT_FALSE(action->icon().isNull()) << name.toStdString();
        EXPECT_FALSE(action->toolTip().isEmpty()) << name.toStdString();
        EXPECT_EQ(action->shortcut(), QKeySequence(shortcut)) << name.toStdString();
    }
}

TEST_F(MainWindowProjectTests, UndoAndRedoFollowSessionAvailability)
{
    auto* undo = actionNamed("Undo");
    auto* redo = actionNamed("Redo");
    ASSERT_NE(undo, nullptr);
    ASSERT_NE(redo, nullptr);

    session.setProject({.canUndo = true, .canRedo = false});

    EXPECT_TRUE(undo->isEnabled());
    EXPECT_FALSE(redo->isEnabled());
}

TEST_F(MainWindowProjectTests, UndoAndRedoExecuteTheirCommands)
{
    session.setProject({.canUndo = true, .canRedo = true});

    trigger("Undo");
    trigger("Redo");

    ASSERT_EQ(session.executed.size(), 2U);
    EXPECT_TRUE(std::holds_alternative<Undo>(session.executed[0]));
    EXPECT_TRUE(std::holds_alternative<Redo>(session.executed[1]));
}

TEST_P(ActiveSimulationProjectTests, ProjectAndHistoryControlsDisableDuringActiveSimulation)
{
    session.setProject({.canUndo = true, .canRedo = true});
    auto* recent = recentMenu();
    ASSERT_NE(recent, nullptr);

    session.changeTo(GetParam());

    for (const auto* name : {"New", "Open", "Save", "Save as", "Undo", "Redo"}) {
        auto* action = actionNamed(name);
        ASSERT_NE(action, nullptr) << name;
        EXPECT_FALSE(action->isEnabled()) << name;
    }
    EXPECT_FALSE(recent->isEnabled());
}

INSTANTIATE_TEST_SUITE_P(RunningAndPaused, ActiveSimulationProjectTests,
                         ::testing::Values(SimulationState::Running, SimulationState::Paused));

TEST_F(MainWindowProjectTests, SaveWithFolderExecutesWithoutDialog)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});

    trigger("Save");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<SaveProject>(session.executed.front()));
    EXPECT_FALSE(std::get<SaveProject>(session.executed.front()).path.has_value());
}

TEST_F(MainWindowProjectTests, SaveWithoutFolderAppendsZenerExtension)
{
    choosePathInFileDialog(tempDir.path(), "filter");

    trigger("Save");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<SaveProject>(session.executed.front()));
    const auto& path = std::get<SaveProject>(session.executed.front()).path;
    ASSERT_TRUE(path.has_value());
    EXPECT_EQ(*path, QDir(tempDir.path()).filePath("filter.zener").toStdString());
}

TEST_F(MainWindowProjectTests, RejectedSaveShowsSessionMessage)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    session.nextResult = {.code = "project_unwritable", .message = "permission denied on folder"};

    trigger("Save");

    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("permission denied on folder"));
}

TEST_F(MainWindowProjectTests, WindowTitleShowsProjectNameAndModifiedMark)
{
    const auto untitledClean = window->windowTitle();

    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    const auto namedDirty = window->windowTitle();
    session.setProject({.path = "/tmp/filter.zener", .modified = false});
    const auto namedClean = window->windowTitle();

    EXPECT_THAT(untitledClean.toStdString(), HasSubstr("Zener"));
    EXPECT_THAT(namedDirty.toStdString(), HasSubstr("filter"));
    EXPECT_THAT(namedDirty.toStdString(), HasSubstr("*"));
    EXPECT_THAT(namedClean.toStdString(), HasSubstr("filter"));
    EXPECT_EQ(namedClean.indexOf('*'), -1);
}

TEST_F(MainWindowProjectTests, CloseWithUnsavedChangesCancelsWithoutCommand)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    window->show();
    clickMessageBoxButton(QMessageBox::Cancel);

    const bool closed = window->close();

    EXPECT_FALSE(closed);
    EXPECT_TRUE(window->isVisible());
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(MainWindowProjectTests, CloseWithUnsavedChangesDiscardsAndCloses)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    window->show();
    bool prompted = false;
    clickMessageBoxButton(QMessageBox::Discard, &prompted);

    const bool closed = window->close();

    EXPECT_TRUE(prompted);
    EXPECT_TRUE(closed);
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(MainWindowProjectTests, CloseWithUnsavedChangesStaysOpenWhenSaveFails)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    session.nextResult = {.code = "project_unwritable", .message = "disk full"};
    window->show();
    clickMessageBoxButton(QMessageBox::Save);

    const bool closed = window->close();

    EXPECT_FALSE(closed);
    EXPECT_TRUE(window->isVisible());
    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("disk full"));
}

TEST_F(MainWindowProjectTests, NewWithUnsavedChangesSavesThenStartsNewProject)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    clickMessageBoxButton(QMessageBox::Save);

    trigger("New");

    ASSERT_EQ(session.executed.size(), 2U);
    EXPECT_TRUE(std::holds_alternative<SaveProject>(session.executed[0]));
    EXPECT_TRUE(std::holds_alternative<NewProject>(session.executed[1]));
}

TEST_F(MainWindowProjectTests, OutsideChangesReplaceRetriesSaveWithReplaceFlag)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
        session.executed.push_back(command);
        if (const auto* save = std::get_if<SaveProject>(&command);
            save != nullptr && !save->replace_outside_changes.value_or(false)) {
            return CommandResult{.code = "project_changed_outside", .message = "files changed"};
        }
        return CommandResult{};
    });
    QString promptText;
    clickMessageBoxText("Replace", &promptText);

    trigger("Save");

    EXPECT_THAT(promptText.toStdString(), HasSubstr("discard"));
    ASSERT_EQ(session.executed.size(), 2U);
    ASSERT_TRUE(std::holds_alternative<SaveProject>(session.executed[1]));
    EXPECT_TRUE(std::get<SaveProject>(session.executed[1]).replace_outside_changes.value_or(false));
}

TEST_F(MainWindowProjectTests, OutsideChangesLoadReopensProjectWithoutSecondPrompt)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
        session.executed.push_back(command);
        if (std::holds_alternative<SaveProject>(command)) {
            return CommandResult{.code = "project_changed_outside", .message = "files changed"};
        }
        return CommandResult{};
    });
    clickMessageBoxText("Load");

    trigger("Save");

    ASSERT_EQ(session.executed.size(), 2U);
    ASSERT_TRUE(std::holds_alternative<OpenProject>(session.executed[1]));
    EXPECT_EQ(std::get<OpenProject>(session.executed[1]).path, "/tmp/filter.zener");
}

TEST_F(MainWindowProjectTests, OutsideChangesCancelWhileClosingKeepsWindowOpen)
{
    session.setProject({.path = "/tmp/filter.zener", .modified = true});
    session.nextResult = {.code = "project_changed_outside", .message = "files changed"};
    window->show();
    QTimer::singleShot(0, window.get(), [this] {
        auto* first = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        ASSERT_NE(first, nullptr);
        QTimer::singleShot(0, window.get(), [] {
            auto* second = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            ASSERT_NE(second, nullptr);
            second->button(QMessageBox::Cancel)->click();
        });
        first->button(QMessageBox::Save)->click();
    });

    const bool closed = window->close();

    EXPECT_FALSE(closed);
    EXPECT_TRUE(window->isVisible());
    ASSERT_EQ(session.executed.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<SaveProject>(session.executed.front()));
}

TEST_F(MainWindowProjectTests, RecentProjectsOrderDeduplicatesAndPersistsBetweenRuns)
{
    const auto projectA = makeProjectFolder("a.zener");
    const auto projectB = makeProjectFolder("b.zener");
    QSettings settings(tempDir.filePath("recent.ini"), QSettings::IniFormat);
    window->useSettings(settings);
    enableOpenEcho();

    openFolderThroughDialog(projectA);
    openFolderThroughDialog(projectB);
    openFolderThroughDialog(projectA);
    auto reopened = std::make_unique<MainWindow>(session);
    reopened->useSettings(settings);

    auto* menu = reopened->findChild<QMenu*>("recentProjectsMenu");
    ASSERT_NE(menu, nullptr);
    EXPECT_EQ(recentPaths(*menu), QStringList({projectA, projectB}));
}

TEST_F(MainWindowProjectTests, RecentProjectsRemovesDeletedFolder)
{
    const auto deletedFolder = makeProjectFolder("gone.zener");
    QSettings settings(tempDir.filePath("recent.ini"), QSettings::IniFormat);
    window->useSettings(settings);
    enableOpenEcho();
    openFolderThroughDialog(deletedFolder);
    std::filesystem::remove_all(deletedFolder.toStdString());
    session.nextResult = {.code = "project_unreadable", .message = "missing folder"};
    ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
        session.executed.push_back(command);
        return session.nextResult;
    });
    auto* menu = recentMenu();
    ASSERT_NE(menu, nullptr);
    ASSERT_FALSE(menu->actions().isEmpty());

    menu->actions().front()->trigger();

    EXPECT_TRUE(recentPaths(*menu).isEmpty());
    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("missing folder"));
}

TEST_F(MainWindowProjectTests, RecentProjectsKeepsLockedFolderAndShowsError)
{
    const auto lockedFolder = makeProjectFolder("busy.zener");
    QSettings settings(tempDir.filePath("recent.ini"), QSettings::IniFormat);
    window->useSettings(settings);
    enableOpenEcho();
    openFolderThroughDialog(lockedFolder);
    ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
        session.executed.push_back(command);
        return CommandResult{.code = "project_locked", .message = "locked by 1234"};
    });
    auto* menu = recentMenu();
    ASSERT_NE(menu, nullptr);
    ASSERT_FALSE(menu->actions().isEmpty());

    menu->actions().front()->trigger();

    EXPECT_EQ(recentPaths(*menu), QStringList({lockedFolder}));
    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("locked by 1234"));
}

TEST_F(MainWindowProjectTests, RecentProjectsKeepsUnreadableParentFolderWithoutThrowing)
{
    const auto parent = makeProjectFolder("restricted");
    const auto unreadableFolder = makeProjectFolder("restricted/secret.zener");
    enableOpenEcho();
    openFolderThroughDialog(unreadableFolder);
    lockParentDirectory(parent);
    ON_CALL(session, execute(_)).WillByDefault([this](const Command& command) {
        session.executed.push_back(command);
        return CommandResult{.code = "project_unreadable", .message = "permission denied"};
    });
    auto* menu = recentMenu();
    ASSERT_NE(menu, nullptr);
    ASSERT_FALSE(menu->actions().isEmpty());

    EXPECT_NO_THROW(menu->actions().front()->trigger());

    EXPECT_EQ(recentPaths(*menu), QStringList({unreadableFolder}));
    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("permission denied"));
}

TEST_F(MainWindowProjectTests, RecentProjectsMenuShowsPathTooltips)
{
    auto* menu = recentMenu();
    ASSERT_NE(menu, nullptr);

    const bool visible = menu->toolTipsVisible();

    EXPECT_TRUE(visible);
}

TEST_F(MainWindowProjectTests, HelpWindowListsProjectAndHistoryShortcuts)
{
    auto* helpAction = actionNamed("Help");
    ASSERT_NE(helpAction, nullptr);

    helpAction->trigger();

    auto* dialog = window->findChild<HelpDialog*>();
    ASSERT_NE(dialog, nullptr);
    auto* text = dialog->findChild<QLabel*>();
    ASSERT_NE(text, nullptr);
    EXPECT_THAT(text->text().toStdString(), HasSubstr("Undo"));
    EXPECT_THAT(text->text().toStdString(), HasSubstr("Save"));
}

}
