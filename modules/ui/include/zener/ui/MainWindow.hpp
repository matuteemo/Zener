#pragma once

#include <zener/contracts/IComponentResolver.hpp>
#include <zener/session/ISession.hpp>

#include <QList>
#include <QMainWindow>
#include <QPointer>
#include <QString>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class QAction;
class QCloseEvent;
class QComboBox;
class QLabel;
class QMenu;
class QSettings;

namespace zener::ui {

class ComponentLibraryPanel;
class HelpDialog;
class MultimeterPanel;
class OscilloscopePanel;
class SchematicCanvas;
class SignalPlot;
struct SignalChoice;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(session::ISession& session, QWidget* parent = nullptr);
    MainWindow(session::ISession& session, const contracts::IComponentResolver& library, QWidget* parent = nullptr);
    ~MainWindow() override;

    void tick();
    void reportError(const QString& message);
    void saveLayoutState(QSettings& settings) const;
    void restoreLayoutState(QSettings& settings);
    void useSettings(QSettings& settings);
    QString stateText() const;
    QString speedText() const;
    QString errorText() const;
    QString overloadText() const;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void addHeaderToolBar();
    void addLibraryPanel();
    void addSignalPanel();
    void addStatusLabels();
    void openHelp();
    void execute(const contracts::Command& command);
    void newProject();
    void openProject();
    void openRecentProject(const QString& path);
    void openProjectAt(const QString& path, bool fromRecent);
    bool saveProject();
    bool saveProjectAs();
    bool handleSaveResult(const session::CommandResult& result, std::optional<std::string> targetPath);
    bool confirmUnsavedChanges();
    void showProject();
    void rebuildRecentMenu();
    void rememberRecentProject(const QString& path);
    void removeRecentProject(const QString& path);
    QString startingDirectory() const;
    void play();
    void clear();
    void edit(const std::string& componentId);
    void showCircuit();
    void showChoices();
    void fill(QComboBox& list, std::optional<std::size_t> current) const;
    void choose(int item, std::optional<std::size_t>& choice);
    void showSimulation();
    void showOverloads();
    void showSamples();
    void syncInstrumentPanels();
    void refreshInstruments();
    void refreshInstrumentSettings();
    void refreshInstrumentSpectra();

    session::ISession& usedSession;
    const contracts::IComponentResolver* usedLibrary{};
    SchematicCanvas* canvas;
    SignalPlot* plot;
    QComboBox* selector;
    QComboBox* comparisonSelector;
    ComponentLibraryPanel* libraryPanel{};
    QPointer<HelpDialog> helpDialog;
    QMenu* recentProjectsMenu{};
    QAction* undoAction{};
    QAction* redoAction{};
    QAction* playAction{};
    QAction* pauseAction{};
    QAction* stopAction{};
    QList<QAction*> editingActions;
    QPointer<QSettings> userSettings;
    QStringList recentProjects;
    QLabel* stateLabel;
    QLabel* speedLabel;
    QLabel* overloadLabel;
    QLabel* errorLabel;
    QString reportedError;
    std::vector<SignalChoice> choices;
    std::optional<std::size_t> chosen;
    std::optional<std::size_t> comparedChoice;
    std::map<std::string, QPointer<OscilloscopePanel>> oscilloscopePanels;
    std::map<std::string, QPointer<MultimeterPanel>> multimeterPanels;
    session::Subscription subscription;
};

}
