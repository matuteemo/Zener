#include <zener/ui/MainWindow.hpp>

#include "OverloadText.hpp"
#include "ProjectFiles.hpp"
#include "SignalChoices.hpp"

#include <zener/ui/ComponentLibraryPanel.hpp>
#include <zener/ui/HelpDialog.hpp>
#include <zener/ui/MultimeterPanel.hpp>
#include <zener/ui/OscilloscopePanel.hpp>
#include <zener/ui/ParameterDialog.hpp>
#include <zener/ui/SchematicCanvas.hpp>
#include <zener/ui/SignalPlot.hpp>
#include <zener/ui/UiIcons.hpp>

#include <QAction>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QPixmap>
#include <QSettings>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iterator>
#include <set>
#include <system_error>
#include <utility>

namespace zener::ui {

namespace {

using contracts::SimulationState;

constexpr std::chrono::milliseconds framePeriod{16};
constexpr int swatchSize = 12;
constexpr int layoutStateVersion = 1;
constexpr auto layoutStateKey = "layout/state";

constexpr auto gestures = "Click: place, draw a wire, or select a component or a wire\n"
                          "Click on a pin or a wire, double click or Enter: finish the wire\n"
                          "Ctrl + click: add to the selection or take out\n"
                          "Drag a component or a wire: move the selection\n"
                          "Drag an end of the only selected wire: take it off its pin\n"
                          "Drag from an empty place: select with a box, Ctrl to add\n"
                          "Drag a name such as R1: move the text\n"
                          "Double click on a component or its name: edit its name and values\n"
                          "Delete: delete the selection\n"
                          "R: rotate before placing\n"
                          "Wheel: zoom\n"
                          "Middle button: move the view\n"
                          "Esc: cancel or clear the selection\n\n"
                          "Click on a switch during a run: open or close it\n"
                          "Space: open or close the selected switches\n"
                          "Hold a push button, or Space: keep it closed\n"
                          "Drag a potentiometer during a run: move its wiper\n"
                          "Arrows: move the wiper of the selected potentiometers\n\n"
                          "Voltage / current probe buttons: place a probe on a wire or a two-pin component pin (also during a run)\n"
                          "Drag a probe: move it (also during a run)\n"
                          "Double click on a probe: edit its label";

QString helpText()
{
    const auto shortcut = [](QKeySequence::StandardKey key) {
        return QKeySequence(key).toString(QKeySequence::NativeText);
    };
    return QString("%1: New project\n"
                   "%2: Open project\n"
                   "%3: Save project\n"
                   "%4: Save project as\n"
                   "%5: Undo\n"
                   "%6: Redo\n\n%7")
        .arg(shortcut(QKeySequence::New), shortcut(QKeySequence::Open), shortcut(QKeySequence::Save),
             shortcut(QKeySequence::SaveAs), shortcut(QKeySequence::Undo), shortcut(QKeySequence::Redo), gestures);
}

bool isActive(SimulationState state)
{
    return state == SimulationState::Running || state == SimulationState::Paused;
}

QString nameOf(SimulationState state)
{
    switch (state) {
    case SimulationState::Running:
        return "Running";
    case SimulationState::Paused:
        return "Paused";
    case SimulationState::Failed:
        return "Failed";
    case SimulationState::Stopped:
        break;
    }
    return "Stopped";
}

QIcon swatchOf(const QColor& color)
{
    QPixmap swatch(swatchSize, swatchSize);
    swatch.fill(color);
    return QIcon(swatch);
}

}

MainWindow::MainWindow(session::ISession& session, QWidget* parent)
    : QMainWindow(parent)
    , usedSession(session)
    , canvas(new SchematicCanvas(this))
    , plot(new SignalPlot(this))
    , selector(new QComboBox(this))
    , comparisonSelector(new QComboBox(this))
    , stateLabel(new QLabel(this))
    , speedLabel(new QLabel(this))
    , overloadLabel(new QLabel(this))
    , errorLabel(new QLabel(this))
{
    setWindowTitle("Zener");
    setCentralWidget(canvas);
    addLibraryPanel();
    addHeaderToolBar();
    addSignalPanel();
    addStatusLabels();
    connect(canvas, &SchematicCanvas::commandReady, this, &MainWindow::execute);
    connect(canvas, &SchematicCanvas::editRequested, this, &MainWindow::edit);
    connect(canvas, &SchematicCanvas::placementRejected, this, &MainWindow::reportError);
    subscription = usedSession.subscribe([this](const session::Event& event) {
        if (event == session::Event::CircuitChanged) {
            showCircuit();
        } else if (event == session::Event::InstrumentChanged) {
            refreshInstrumentSettings();
            return;
        } else if (event == session::Event::SpectrumReady) {
            refreshInstrumentSpectra();
            return;
        } else if (event == session::Event::OverloadsChanged) {
            showOverloads();
            return;
        } else if (event == session::Event::ProjectChanged) {
            showProject();
            return;
        } else if (event == session::Event::SimulationStateChanged) {
            showSimulation();
            showOverloads();
            refreshInstrumentSpectra();
            return;
        }
        showSimulation();
    });
    showCircuit();
    showSimulation();
    showProject();
    auto* frames = new QTimer(this);
    frames->setTimerType(Qt::PreciseTimer);
    connect(frames, &QTimer::timeout, this, &MainWindow::tick);
    frames->start(framePeriod);
}

MainWindow::MainWindow(session::ISession& session, const contracts::IComponentResolver& library, QWidget* parent)
    : MainWindow(session, parent)
{
    usedLibrary = &library;
}

MainWindow::~MainWindow() = default;

void MainWindow::tick()
{
    if (isActive(usedSession.simulation().state)) {
        usedSession.advance();
        showSimulation();
    }
}

void MainWindow::reportError(const QString& message)
{
    reportedError = message;
    showSimulation();
}

void MainWindow::saveLayoutState(QSettings& settings) const
{
    settings.setValue(layoutStateKey, saveState(layoutStateVersion));
}

void MainWindow::restoreLayoutState(QSettings& settings)
{
    const auto stored = settings.value(layoutStateKey).toByteArray();
    if (!stored.isEmpty()) {
        restoreState(stored, layoutStateVersion);
    }
}

void MainWindow::useSettings(QSettings& settings)
{
    userSettings = &settings;
    recentProjects = loadRecentProjects(settings);
    rebuildRecentMenu();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (confirmUnsavedChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

QString MainWindow::stateText() const
{
    return stateLabel->text();
}

QString MainWindow::speedText() const
{
    return speedLabel->text();
}

QString MainWindow::errorText() const
{
    return errorLabel->text();
}

QString MainWindow::overloadText() const
{
    return overloadLabel->text();
}

void MainWindow::addLibraryPanel()
{
    libraryPanel = new ComponentLibraryPanel(this);
    addDockWidget(Qt::LeftDockWidgetArea, libraryPanel);
    connect(libraryPanel, &ComponentLibraryPanel::componentChosen, this,
            [this](const std::string& id) { canvas->startPlacement(id); });
}

void MainWindow::addHeaderToolBar()
{
    auto* tools = addToolBar("Controls");
    tools->setObjectName("mainToolBar");
    tools->setToolButtonStyle(Qt::ToolButtonIconOnly);

    auto* newAction = tools->addAction(toolbarIcon(ToolbarIcon::NewProject), "New", this, &MainWindow::newProject);
    newAction->setToolTip("New project");
    newAction->setShortcut(QKeySequence::New);
    editingActions.append(newAction);

    recentProjectsMenu = new QMenu("Recent projects", this);
    recentProjectsMenu->setObjectName("recentProjectsMenu");
    recentProjectsMenu->setToolTipsVisible(true);
    rebuildRecentMenu();

    auto* openAction =
        tools->addAction(toolbarIcon(ToolbarIcon::OpenProject), "Open", this, &MainWindow::openProject);
    openAction->setToolTip("Open project");
    openAction->setShortcut(QKeySequence::Open);
    openAction->setMenu(recentProjectsMenu);
    if (auto* button = qobject_cast<QToolButton*>(tools->widgetForAction(openAction)); button != nullptr) {
        button->setPopupMode(QToolButton::MenuButtonPopup);
    }
    editingActions.append(openAction);

    auto* saveAction = tools->addAction(toolbarIcon(ToolbarIcon::SaveProject), "Save", this,
                                        [this] { saveProject(); });
    saveAction->setToolTip("Save project");
    saveAction->setShortcut(QKeySequence::Save);
    editingActions.append(saveAction);

    auto* saveAsAction = tools->addAction(toolbarIcon(ToolbarIcon::SaveProjectAs), "Save as", this,
                                          [this] { saveProjectAs(); });
    saveAsAction->setToolTip("Save project as");
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    editingActions.append(saveAsAction);

    tools->addSeparator();
    undoAction = tools->addAction(toolbarIcon(ToolbarIcon::Undo), "Undo", this, [this] { execute(contracts::Undo{}); });
    undoAction->setToolTip("Undo");
    undoAction->setShortcut(QKeySequence::Undo);
    redoAction = tools->addAction(toolbarIcon(ToolbarIcon::Redo), "Redo", this, [this] { execute(contracts::Redo{}); });
    redoAction->setToolTip("Redo");
    redoAction->setShortcut(QKeySequence::Redo);

    tools->addSeparator();
    tools->addAction(libraryPanel->toggleViewAction());
    tools->addSeparator();
    playAction = tools->addAction(toolbarIcon(ToolbarIcon::Play), "Play", this, &MainWindow::play);
    playAction->setToolTip("Play");
    pauseAction = tools->addAction(toolbarIcon(ToolbarIcon::Pause), "Pause", this,
                                   [this] { execute(contracts::PauseSimulation{}); });
    pauseAction->setToolTip("Pause");
    stopAction = tools->addAction(toolbarIcon(ToolbarIcon::Stop), "Stop", this,
                                  [this] { execute(contracts::StopSimulation{}); });
    stopAction->setToolTip("Stop");
    tools->addSeparator();
    auto* voltageProbeAction = tools->addAction(toolbarIcon(ToolbarIcon::VoltageProbe), "Voltage probe", this, [this] {
        canvas->startProbePlacement(SchematicCanvas::ProbeKind::Voltage);
    });
    voltageProbeAction->setToolTip("Voltage probe");
    auto* currentProbeAction = tools->addAction(toolbarIcon(ToolbarIcon::CurrentProbe), "Current probe", this, [this] {
        canvas->startProbePlacement(SchematicCanvas::ProbeKind::Current);
    });
    currentProbeAction->setToolTip("Current probe");
    tools->addSeparator();
    auto* clearAction = tools->addAction(toolbarIcon(ToolbarIcon::Clear), "Clear", this, &MainWindow::clear);
    clearAction->setToolTip("Clear");
    editingActions.append(clearAction);
    auto* spacer = new QWidget(tools);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tools->addWidget(spacer);
    auto* helpAction = tools->addAction(toolbarIcon(ToolbarIcon::Help), "Help", this, &MainWindow::openHelp);
    helpAction->setToolTip("Mouse and keys");
}

void MainWindow::addSignalPanel()
{
    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    auto* selectors = new QHBoxLayout;
    comparisonSelector->setObjectName("comparison");
    comparisonSelector->setAccessibleName("Compare with");
    auto* selectorLabel = new QLabel("Signal", content);
    selectorLabel->setBuddy(selector);
    selectors->addWidget(selectorLabel);
    selectors->addWidget(selector, 1);
    selectors->addWidget(new QLabel("Compare with", content));
    selectors->addWidget(comparisonSelector, 1);
    layout->addLayout(selectors);
    layout->addWidget(plot, 1);
    auto* panel = new QDockWidget("Signal", this);
    panel->setObjectName("signalDock");
    panel->setWidget(content);
    addDockWidget(Qt::BottomDockWidgetArea, panel);
    connect(selector, &QComboBox::activated, this, [this](int item) { choose(item, chosen); });
    connect(comparisonSelector, &QComboBox::activated, this, [this](int item) { choose(item, comparedChoice); });
}

void MainWindow::openHelp()
{
    if (!helpDialog) {
        helpDialog = new HelpDialog(helpText(), this);
    }
    helpDialog->show();
    helpDialog->raise();
    helpDialog->activateWindow();
}

void MainWindow::addStatusLabels()
{
    overloadLabel->setStyleSheet("color: #b4533c; font-weight: 600;");
    overloadLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    overloadLabel->setVisible(false);
    errorLabel->setStyleSheet("color: #b4533c");
    errorLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(stateLabel);
    statusBar()->addWidget(speedLabel);
    statusBar()->addWidget(overloadLabel, 1);
    statusBar()->addWidget(errorLabel, 1);
}

void MainWindow::execute(const contracts::Command& command)
{
    const auto result = usedSession.execute(command);
    reportedError = QString::fromStdString(result.message);
    showSimulation();
}

void MainWindow::newProject()
{
    if (!confirmUnsavedChanges()) {
        return;
    }
    execute(contracts::NewProject{});
}

void MainWindow::openProject()
{
    if (!confirmUnsavedChanges()) {
        return;
    }
    const auto chosenFolder = chooseProjectToOpen(this, startingDirectory());
    if (!chosenFolder) {
        return;
    }
    openProjectAt(*chosenFolder, false);
}

void MainWindow::openRecentProject(const QString& path)
{
    if (!confirmUnsavedChanges()) {
        return;
    }
    openProjectAt(path, true);
}

void MainWindow::openProjectAt(const QString& path, bool fromRecent)
{
    const auto result = usedSession.execute(contracts::OpenProject{.path = path.toStdString()});
    reportedError = QString::fromStdString(result.message);
    showSimulation();
    if (result.ok()) {
        if (const auto opened = usedSession.project().path; opened && !opened->empty()) {
            rememberRecentProject(QString::fromStdString(*opened));
        }
    } else if (fromRecent) {
        std::error_code statusError;
        const bool exists = std::filesystem::exists(path.toStdString(), statusError);
        if (!statusError && !exists) {
            removeRecentProject(path);
        }
    }
}

bool MainWindow::saveProject()
{
    if (const auto path = usedSession.project().path; !path || path->empty()) {
        return saveProjectAs();
    }
    const auto result = usedSession.execute(contracts::SaveProject{});
    return handleSaveResult(result, std::nullopt);
}

bool MainWindow::saveProjectAs()
{
    const auto chosenFolder = chooseProjectToSaveAs(this, startingDirectory());
    if (!chosenFolder) {
        return false;
    }
    const auto path = chosenFolder->toStdString();
    const auto result = usedSession.execute(contracts::SaveProject{.path = path});
    return handleSaveResult(result, path);
}

bool MainWindow::handleSaveResult(const session::CommandResult& result, std::optional<std::string> targetPath)
{
    if (result.ok()) {
        reportedError.clear();
        showSimulation();
        if (const auto saved = usedSession.project().path; saved && !saved->empty()) {
            rememberRecentProject(QString::fromStdString(*saved));
        }
        return true;
    }
    if (result.code == "project_changed_outside") {
        const auto choice = askOutsideChanges(this, !isActive(usedSession.simulation().state));
        if (choice == OutsideChoice::Replace) {
            const auto retry = usedSession.execute(
                contracts::SaveProject{.path = std::move(targetPath), .replace_outside_changes = true});
            reportedError = QString::fromStdString(retry.message);
            showSimulation();
            if (retry.ok()) {
                if (const auto saved = usedSession.project().path; saved && !saved->empty()) {
                    rememberRecentProject(QString::fromStdString(*saved));
                }
                return true;
            }
            return false;
        }
        if (choice == OutsideChoice::Load) {
            if (const auto currentPath = usedSession.project().path; currentPath && !currentPath->empty()) {
                openProjectAt(QString::fromStdString(*currentPath), false);
            }
        }
        return false;
    }
    reportedError = QString::fromStdString(result.message);
    showSimulation();
    return false;
}

bool MainWindow::confirmUnsavedChanges()
{
    if (!usedSession.project().modified) {
        return true;
    }
    switch (askUnsavedChanges(this)) {
    case UnsavedChoice::Save:
        return saveProject();
    case UnsavedChoice::Discard:
        return true;
    case UnsavedChoice::Cancel:
        return false;
    }
    return false;
}

void MainWindow::showProject()
{
    const auto project = usedSession.project();
    const auto simulating = isActive(usedSession.simulation().state);
    setWindowTitle(formatWindowTitle(project));
    if (undoAction != nullptr) {
        undoAction->setEnabled(!simulating && project.canUndo);
    }
    if (redoAction != nullptr) {
        redoAction->setEnabled(!simulating && project.canRedo);
    }
    if (recentProjectsMenu != nullptr) {
        recentProjectsMenu->setEnabled(!simulating);
    }
}

void MainWindow::rebuildRecentMenu()
{
    if (recentProjectsMenu == nullptr) {
        return;
    }
    recentProjectsMenu->clear();
    if (recentProjects.isEmpty()) {
        auto* empty = recentProjectsMenu->addAction("No recent projects");
        empty->setEnabled(false);
        return;
    }
    for (const auto& path : std::as_const(recentProjects)) {
        auto* action = recentProjectsMenu->addAction(QFileInfo(path).fileName());
        action->setData(path);
        action->setToolTip(path);
        connect(action, &QAction::triggered, this, [this, path] { openRecentProject(path); });
    }
}

void MainWindow::rememberRecentProject(const QString& path)
{
    recentProjects = recordRecentProject(std::move(recentProjects), path);
    if (userSettings) {
        saveRecentProjects(*userSettings, recentProjects);
    }
    rebuildRecentMenu();
}

void MainWindow::removeRecentProject(const QString& path)
{
    recentProjects.removeAll(path);
    if (userSettings) {
        saveRecentProjects(*userSettings, recentProjects);
    }
    rebuildRecentMenu();
}

QString MainWindow::startingDirectory() const
{
    if (const auto path = usedSession.project().path; path && !path->empty()) {
        return QFileInfo(QString::fromStdString(*path)).absolutePath();
    }
    return QDir::homePath();
}

void MainWindow::play()
{
    if (usedSession.simulation().state == SimulationState::Paused) {
        execute(contracts::ResumeSimulation{});
    } else {
        execute(contracts::StartSimulation{});
    }
}

void MainWindow::clear()
{
    const auto circuit = usedSession.circuit();
    contracts::DeleteElements deletion;
    std::ranges::transform(circuit.components, std::back_inserter(deletion.element_ids), &contracts::Component::id);
    std::ranges::transform(circuit.wires, std::back_inserter(deletion.element_ids), &contracts::Wire::id);
    if (circuit.probes) {
        std::ranges::transform(*circuit.probes, std::back_inserter(deletion.element_ids), &contracts::Probe::id);
    }
    if (!deletion.element_ids.empty()) {
        execute(deletion);
    }
}

void MainWindow::edit(const std::string& componentId)
{
    if (const auto circuit = usedSession.circuit(); circuit.probes) {
        if (const auto probe = std::ranges::find(*circuit.probes, componentId, &contracts::Probe::id);
            probe != circuit.probes->end()) {
            QInputDialog dialog(this);
            dialog.setWindowTitle("Probe label");
            dialog.setLabelText("Label for " + QString::fromStdString(probe->reference) + " (empty for default):");
            dialog.setTextValue(QString::fromStdString(probe->label.value_or("")));
            if (dialog.exec() == QDialog::Accepted) {
                const auto nextLabel = dialog.textValue().toStdString();
                if (nextLabel != probe->label.value_or("")) {
                    execute(contracts::SetProbeLabel{.probe_id = probe->id, .label = nextLabel});
                }
            }
            return;
        }
    }
    if (usedSession.oscilloscopeSettings(componentId)) {
        auto& panel = oscilloscopePanels[componentId];
        if (!panel) {
            panel = new OscilloscopePanel(usedSession, componentId, this);
        }
        panel->show();
        panel->raise();
        panel->activateWindow();
        return;
    }
    if (usedSession.multimeterSettings(componentId)) {
        auto& panel = multimeterPanels[componentId];
        if (!panel) {
            panel = new MultimeterPanel(usedSession, componentId, this);
        }
        panel->show();
        panel->raise();
        panel->activateWindow();
        return;
    }
    if (isActive(usedSession.simulation().state)) {
        return;
    }
    const auto shown = usedSession.circuit().components;
    const auto component = std::ranges::find(shown, componentId, &contracts::Component::id);
    if (component == shown.end()) {
        return;
    }
    const auto descriptor = usedLibrary != nullptr ? usedLibrary->resolve(component->library_id) : std::nullopt;
    auto dialog = descriptor ? std::make_unique<ParameterDialog>(*component, *descriptor, this)
                             : std::make_unique<ParameterDialog>(*component, this);
    dialog->exec();
    if (const auto command = dialog->command()) {
        execute(*command);
    }
}

void MainWindow::showCircuit()
{
    const auto circuit = usedSession.circuit();
    std::set<std::string> measurable;
    for (const auto& component : circuit.components) {
        if (usedSession.samples(session::ComponentCurrent{component.id})) {
            measurable.insert(component.id);
        }
    }
    canvas->setCurrentMeasurableComponents(std::move(measurable));
    canvas->setCircuit(circuit, usedSession.nets());
    showChoices();
    syncInstrumentPanels();
    showOverloads();
}

void MainWindow::showChoices()
{
    auto updated = signalChoices(usedSession);
    for (auto* choice : {&chosen, &comparedChoice}) {
        *choice = *choice ? findSameSignal(choices[**choice], updated) : std::nullopt;
    }
    if (!chosen) {
        comparedChoice.reset();
    }
    choices = std::move(updated);
    fill(*selector, chosen);
    fill(*comparisonSelector, comparedChoice);
    comparisonSelector->setEnabled(chosen.has_value());
}

void MainWindow::fill(QComboBox& list, std::optional<std::size_t> current) const
{
    const QSignalBlocker blocker(list);
    list.clear();
    list.addItem("None");
    for (const auto& choice : choices) {
        list.addItem(choice.color ? swatchOf(*choice.color) : QIcon(), choice.label);
    }
    list.setCurrentIndex(current ? static_cast<int>(*current) + 1 : 0);
}

void MainWindow::choose(int item, std::optional<std::size_t>& choice)
{
    choice = item > 0 ? std::optional{static_cast<std::size_t>(item - 1)} : std::nullopt;
    if (!chosen) {
        comparedChoice.reset();
        comparisonSelector->setCurrentIndex(0);
    }
    comparisonSelector->setEnabled(chosen.has_value());
    showSamples();
    canvas->setFocus();
}

void MainWindow::showSimulation()
{
    const auto view = usedSession.simulation();
    const auto simulating = isActive(view.state);
    playAction->setEnabled(view.state != SimulationState::Running);
    pauseAction->setEnabled(view.state == SimulationState::Running);
    stopAction->setEnabled(view.state != SimulationState::Stopped);
    for (auto* action : std::as_const(editingActions)) {
        action->setEnabled(!simulating);
    }
    showProject();
    libraryPanel->setPlacementEnabled(!simulating);
    stateLabel->setText(nameOf(view.state));
    speedLabel->setText(view.state == SimulationState::Running
                            ? QString::number(view.percentRealTime, 'f', 0) + " % of real time"
                            : QString());
    errorLabel->setText(reportedError.isEmpty() ? QString::fromStdString(view.lastError) : reportedError);
    errorLabel->setToolTip(errorLabel->text());
    canvas->setSimulation(view);
    showSamples();
    refreshInstruments();
}

void MainWindow::showOverloads()
{
    const auto overloads = usedSession.overloads();
    canvas->setOverloads(overloads);
    const auto components = usedSession.circuit().components;
    QStringList details;
    std::set<std::string> affected;
    for (const auto& overload : overloads) {
        const auto found = std::ranges::find(components, overload.componentId, &contracts::Component::id);
        if (found == components.end()) {
            continue;
        }
        affected.insert(found->id);
        details.append(QString::fromStdString(found->reference) + ": " + formatOverload(overload));
    }
    if (details.isEmpty()) {
        overloadLabel->clear();
        overloadLabel->setToolTip({});
        overloadLabel->setVisible(false);
        return;
    }
    overloadLabel->setText(affected.size() == 1
                               ? details.front()
                               : QString::number(affected.size()) + " components exceeded maximum ratings");
    overloadLabel->setToolTip(details.join('\n'));
    overloadLabel->setVisible(true);
}

void MainWindow::syncInstrumentPanels()
{
    const auto components = usedSession.circuit().components;
    const auto exists = [&components](const std::string& id) {
        return std::ranges::find(components, id, &contracts::Component::id) != components.end();
    };
    std::erase_if(oscilloscopePanels, [&](const auto& entry) {
        if (!entry.second) {
            return true;
        }
        if (!exists(entry.first) || !usedSession.oscilloscopeSettings(entry.first)) {
            entry.second->close();
            return true;
        }
        entry.second->refreshSettings();
        entry.second->refreshSpectra();
        return false;
    });
    std::erase_if(multimeterPanels, [&](const auto& entry) {
        if (!entry.second) {
            return true;
        }
        if (!exists(entry.first) || !usedSession.multimeterSettings(entry.first)) {
            entry.second->close();
            return true;
        }
        entry.second->refreshSettings();
        return false;
    });
}

void MainWindow::refreshInstruments()
{
    for (const auto& [id, panel] : oscilloscopePanels) {
        if (panel) {
            panel->refresh();
        }
    }
    for (const auto& [id, panel] : multimeterPanels) {
        if (panel) {
            panel->refresh();
        }
    }
}

void MainWindow::refreshInstrumentSettings()
{
    for (const auto& [id, panel] : oscilloscopePanels) {
        if (panel) {
            panel->refreshSettings();
            panel->refresh();
            panel->refreshSpectra();
        }
    }
    for (const auto& [id, panel] : multimeterPanels) {
        if (panel) {
            panel->refreshSettings();
            panel->refresh();
        }
    }
}

void MainWindow::refreshInstrumentSpectra()
{
    for (const auto& [id, panel] : oscilloscopePanels) {
        if (panel) {
            panel->refreshSpectra();
        }
    }
}

void MainWindow::showSamples()
{
    const auto samplesOf = [this](const SignalChoice& choice) {
        return usedSession.samples(choice.signal).value_or(std::vector<session::Sample>{});
    };
    const SignalChoice nothing{};
    const auto& main = chosen ? choices[*chosen] : nothing;
    const auto isComparing = chosen && comparedChoice;
    const auto& compared = isComparing ? choices[*comparedChoice] : nothing;
    plot->setSignal(main.label, main.unit);
    plot->setSamples(chosen ? samplesOf(main) : std::vector<session::Sample>{});
    plot->setComparison(compared.label, compared.unit);
    plot->setComparisonSamples(isComparing ? samplesOf(compared) : std::vector<session::Sample>{});
}

}
