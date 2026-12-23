#pragma once

#include <zener/session/ISession.hpp>

#include <QList>
#include <QMainWindow>
#include <QString>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class QAction;
class QComboBox;
class QLabel;

namespace zener::ui {

class SchematicCanvas;
class SignalPlot;
struct SignalChoice;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(session::ISession& session, QWidget* parent = nullptr);
    ~MainWindow() override;

    void tick();
    void reportError(const QString& message);
    QString stateText() const;
    QString speedText() const;
    QString errorText() const;

private:
    void addSimulationActions();
    void addComponentActions();
    void addSignalPanel();
    void addGesturePanel();
    void addStatusLabels();
    void execute(const contracts::Command& command);
    void play();
    void clear();
    void edit(const std::string& componentId);
    void showCircuit();
    void showChoices();
    void choose(int item);
    void showSimulation();
    void showSamples();

    session::ISession& usedSession;
    SchematicCanvas* canvas;
    SignalPlot* plot;
    QComboBox* selector;
    QAction* playAction{};
    QAction* pauseAction{};
    QAction* stopAction{};
    QList<QAction*> editingActions;
    QLabel* stateLabel;
    QLabel* speedLabel;
    QLabel* errorLabel;
    QString reportedError;
    std::vector<SignalChoice> choices;
    std::optional<std::size_t> chosen;
    session::Subscription subscription;
};

}
