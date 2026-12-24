#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::Not;
using ::testing::Return;
using ::testing::UnorderedElementsAre;
using zener::contracts::ComponentDescriptor;
using zener::contracts::DeleteElements;
using zener::contracts::IComponentResolver;
using zener::contracts::Limit;
using zener::contracts::Part;
using zener::contracts::PauseSimulation;
using zener::contracts::PlaceComponent;
using zener::contracts::ResumeSimulation;
using zener::contracts::SetParameters;
using zener::contracts::SetSwitch;
using zener::contracts::SimulationState;
using zener::contracts::StartSimulation;
using zener::contracts::StopSimulation;
using zener::session::Event;
using zener::session::Overload;
using zener::session::Sample;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;
using zener::ui::samples::switchBody;

const std::vector<Sample> sourceHistory{{.time = 0, .value = 5}, {.time = 1, .value = 5}};
const std::vector<Sample> middleHistory{{.time = 0, .value = 5}, {.time = 1, .value = 4.8}};
const std::vector<Sample> ledHistory{{.time = 0, .value = 0}, {.time = 1, .value = 12.75e-3}};

class MockComponentResolver : public IComponentResolver {
public:
    MOCK_METHOD(std::optional<ComponentDescriptor>, resolve, (std::string_view), (const, override));
};

QString collectModalLabelText()
{
    auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
    if (dialog == nullptr) {
        return {};
    }
    QStringList texts;
    for (const auto* label : dialog->findChildren<QLabel*>()) {
        texts.append(label->text());
    }
    dialog->reject();
    return texts.join("\n");
}

class MainWindowTests : public MainWindowFixture {
protected:
    void SetUp() override { ASSERT_NO_FATAL_FAILURE(open(session)); }

    void TearDown() override { window.reset(); }

    template <typename Kind>
    bool lastExecutedIs() const
    {
        return !session.executed.empty() && std::holds_alternative<Kind>(session.executed.back());
    }

    NiceMock<FakeSession> session;
};

TEST_F(MainWindowTests, PlayPauseResumeAndStopSendTheirCommandsInOrder)
{
    trigger("Play");
    session.changeTo(SimulationState::Running);
    trigger("Pause");
    session.changeTo(SimulationState::Paused);
    trigger("Play");
    session.changeTo(SimulationState::Running);
    trigger("Stop");

    ASSERT_EQ(session.executed.size(), 4U);
    EXPECT_TRUE(std::holds_alternative<StartSimulation>(session.executed[0]));
    EXPECT_TRUE(std::holds_alternative<PauseSimulation>(session.executed[1]));
    EXPECT_TRUE(std::holds_alternative<ResumeSimulation>(session.executed[2]));
    EXPECT_TRUE(std::holds_alternative<StopSimulation>(session.executed[3]));
}

TEST_F(MainWindowTests, PlayAfterAFailureStartsAgain)
{
    session.changeTo(SimulationState::Failed);

    trigger("Play");

    EXPECT_EQ(session.executed.size(), 1U);
    EXPECT_TRUE(lastExecutedIs<StartSimulation>());
}

TEST_F(MainWindowTests, ClearDeletesEveryElementInOneCommand)
{
    trigger("Clear");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(lastExecutedIs<DeleteElements>());
    EXPECT_THAT(std::get<DeleteElements>(session.executed.front()).element_ids,
                UnorderedElementsAre("V1", "GND1", "S1", "R1", "D1", "W1"));
}

TEST_F(MainWindowTests, PlacedComponentGoesThroughTheSession)
{
    trigger("Resistor");

    click(at(0, 10));

    ASSERT_TRUE(lastExecutedIs<PlaceComponent>());
    const auto& placed = std::get<PlaceComponent>(session.executed.back());
    EXPECT_EQ(placed.library_id, "resistor");
    EXPECT_EQ(placed.reference, "R2");
    EXPECT_EQ(placed.position, at(0, 10));
}

TEST_F(MainWindowTests, EditedParameterGoesThroughTheSession)
{
    QTimer::singleShot(0, window.get(), [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(dialog, nullptr);
        auto* field = dialog->findChild<QLineEdit*>("resistance");
        if (field == nullptr) {
            dialog->reject();
            FAIL() << "the dialog does not edit R1";
        }
        field->setText("470");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });

    emit canvas->editRequested("R1");

    ASSERT_TRUE(lastExecutedIs<SetParameters>());
    EXPECT_EQ(std::get<SetParameters>(session.executed.back()).component_id, "R1");
    EXPECT_DOUBLE_EQ(std::get<SetParameters>(session.executed.back()).parameters.at("resistance"), 470);
}

TEST_F(MainWindowTests, RejectedCommandShowsItsMessage)
{
    session.nextResult = {.code = "invalid_circuit", .message = "pin 'gnd' of GND1 is not connected"};

    trigger("Play");

    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("pin 'gnd' of GND1 is not connected"));
}

TEST_F(MainWindowTests, AcceptedCommandRemovesThePreviousError)
{
    session.nextResult = {.code = "invalid_circuit", .message = "no ground"};
    trigger("Play");
    const auto shown = window->errorText();
    session.nextResult = {};

    trigger("Play");

    EXPECT_FALSE(shown.isEmpty());
    EXPECT_TRUE(window->errorText().isEmpty());
}

TEST_F(MainWindowTests, ReportedErrorIsShown)
{
    window->reportError("missing /somewhere/library");

    EXPECT_EQ(window->errorText().toStdString(), "missing /somewhere/library");
}

struct StateCase {
    std::string name;
    SimulationState state;
};

void PrintTo(const StateCase& shown, std::ostream* output)
{
    *output << shown.name;
}

class MainWindowStateTests : public MainWindowTests, public ::testing::WithParamInterface<StateCase> {};

TEST_P(MainWindowStateTests, StateOfTheSimulationIsShown)
{
    session.changeTo(GetParam().state);

    EXPECT_EQ(window->stateText().toStdString(), GetParam().name);
}

INSTANTIATE_TEST_SUITE_P(EveryState, MainWindowStateTests,
                         ::testing::Values(StateCase{"Stopped", SimulationState::Stopped},
                                           StateCase{"Running", SimulationState::Running},
                                           StateCase{"Paused", SimulationState::Paused},
                                           StateCase{"Failed", SimulationState::Failed}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(MainWindowTests, TickShowsTheSpeedOfTheRun)
{
    session.changeTo(SimulationState::Running);
    session.view.percentRealTime = 97.4;

    window->tick();

    EXPECT_THAT(window->speedText().toStdString(), HasSubstr("97"));
}

TEST_F(MainWindowTests, TickAdvancesOnlyWhileRunningOrPaused)
{
    EXPECT_CALL(session, advance()).Times(2);

    window->tick();
    session.changeTo(SimulationState::Running);
    window->tick();
    session.changeTo(SimulationState::Paused);
    window->tick();
    session.changeTo(SimulationState::Failed);
    window->tick();
}

TEST_F(MainWindowTests, WorkerFailureDuringAPauseIsShown)
{
    session.changeTo(SimulationState::Paused);
    ON_CALL(session, advance()).WillByDefault([this] {
        session.view.lastError = "the worker ended";
        session.changeTo(SimulationState::Failed);
    });

    window->tick();

    EXPECT_EQ(window->stateText(), "Failed");
    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("the worker ended"));
}

TEST_F(MainWindowTests, SelectorOffersEveryMeasurableSignal)
{
    EXPECT_EQ(choices(), (QStringList{"None", "V(V1.positive, S1.1)", "V(S1.2, R1.1)", "V(R1.2, D1.anode)", "I(D1)",
                                      "I(R1)", "I(S1)", "I(V1)"}));
}

TEST_F(MainWindowTests, NetWithASinglePinIsNotOffered)
{
    session.removeComponent("D1", {{0, 1}, {1}, {0, 4}, {4, 6}}, 1);

    EXPECT_EQ(choices(),
              (QStringList{"None", "V(V1.positive, S1.1)", "V(S1.2, R1.1)", "I(R1)", "I(S1)", "I(V1)"}));
}

TEST_F(MainWindowTests, ChosenSignalIsPlottedWithItsUnit)
{
    session.currents["D1"] = ledHistory;
    session.voltages[0] = sourceHistory;
    session.changeTo(SimulationState::Running);

    choose("I(D1)");
    window->tick();
    const auto current = plot->samples();
    const auto currentText = plot->readoutText();
    choose("V(V1.positive, S1.1)");

    EXPECT_EQ(current, ledHistory);
    EXPECT_EQ(currentText, "12.75 mA");
    EXPECT_EQ(plot->samples(), sourceHistory);
    EXPECT_EQ(plot->readoutText(), "5 V");
}

TEST_F(MainWindowTests, ChoosingNoneEmptiesTheGraph)
{
    session.currents["D1"] = ledHistory;
    session.changeTo(SimulationState::Running);
    choose("I(D1)");
    const auto before = plot->samples();

    choose("None");

    EXPECT_EQ(before, ledHistory);
    EXPECT_TRUE(plot->samples().empty());
}

TEST_F(MainWindowTests, GraphStaysOnPauseAndEmptiesOnStop)
{
    session.currents["D1"] = ledHistory;
    session.changeTo(SimulationState::Running);
    choose("I(D1)");
    session.changeTo(SimulationState::Paused);
    window->tick();
    const auto paused = plot->samples();

    session.currents.clear();
    session.changeTo(SimulationState::Stopped);

    EXPECT_EQ(paused, ledHistory);
    EXPECT_TRUE(plot->samples().empty());
    EXPECT_EQ(selector->currentText(), "I(D1)");
}

TEST_F(MainWindowTests, ChosenNetIsKeptWhenAnEarlierComponentIsDeleted)
{
    choose("V(S1.2, R1.1)");
    session.voltages[2] = middleHistory;
    session.voltages[4] = sourceHistory;

    session.removeComponent("V1", {{0}, {1, 2}, {2, 4}, {4, 0}}, 0);
    session.changeTo(SimulationState::Running);
    window->tick();

    EXPECT_EQ(selector->currentText(), "V(S1.2, R1.1)");
    EXPECT_EQ(plot->samples(), middleHistory);
}

TEST_F(MainWindowTests, ChosenNetIsKeptByItsOtherPinsWhenItsFirstComponentIsDeleted)
{
    auto& circuit = session.shownCircuit;
    auto parallel = circuit.components.at(3);
    parallel.id = parallel.reference = "R2";
    circuit.components.push_back(parallel);
    session.shownNets.componentPins.push_back({4, 6});
    session.publish(Event::CircuitChanged);
    choose("V(S1.2, R1.1, R2.1)");

    session.removeComponent("S1", {{0, 1}, {1}, {3, 4}, {4, 1}, {3, 4}}, 1);

    EXPECT_EQ(selector->currentText(), "V(R1.1, R2.1)");
}

TEST_F(MainWindowTests, NothingIsChosenWhenTheChosenComponentIsDeleted)
{
    choose("I(D1)");

    session.removeComponent("D1", {{0, 1}, {1}, {0, 4}, {4, 6}}, 1);

    EXPECT_EQ(selector->currentText(), "None");
}

TEST_F(MainWindowTests, SpaceOperatesTheSelectedSwitchAfterChoosingASignal)
{
    click(switchBody);
    choose("I(D1)");

    ASSERT_NO_FATAL_FAILURE(pressOnTheFocusedWidget(Qt::Key_Space));

    EXPECT_EQ(window->focusWidget(), canvas);
    ASSERT_TRUE(lastExecutedIs<SetSwitch>());
    EXPECT_EQ(std::get<SetSwitch>(session.executed.back()).component_id, "S1");
    EXPECT_TRUE(std::get<SetSwitch>(session.executed.back()).closed);
}

TEST_F(MainWindowTests, ClickOnASwitchDuringARunGoesThroughTheSession)
{
    session.changeTo(SimulationState::Running);

    click(switchBody);

    ASSERT_TRUE(lastExecutedIs<SetSwitch>());
    EXPECT_TRUE(std::get<SetSwitch>(session.executed.back()).closed);
}

TEST_F(MainWindowTests, OverloadsChangedEventMarksCanvasAndClearsOnNewRun)
{
    session.activeOverloads = {
        Overload{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}};

    session.publish(Event::OverloadsChanged);
    const auto canvasText = canvas->overloadText("R1").toStdString();
    const auto summary = window->overloadText().toStdString();
    const auto summaryLower = window->overloadText().toLower().toStdString();
    session.activeOverloads.clear();
    session.changeTo(SimulationState::Running);

    EXPECT_THAT(canvasText, HasSubstr("500 mW"));
    EXPECT_THAT(canvasText, HasSubstr("250 mW"));
    EXPECT_THAT(summary, HasSubstr("R1"));
    EXPECT_THAT(summaryLower, HasSubstr("exceeded"));
    EXPECT_THAT(summaryLower, Not(HasSubstr("destroyed")));
    EXPECT_TRUE(canvas->overloadText("R1").isEmpty());
    EXPECT_TRUE(window->overloadText().isEmpty());
}

TEST_F(MainWindowTests, DeletedOverloadedComponentIsIgnoredByWindow)
{
    session.activeOverloads = {
        Overload{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}};
    session.publish(Event::OverloadsChanged);
    const auto beforeDeletion = window->overloadText();

    session.removeComponent("R1", {{0, 1}, {1}, {0, 4}, {6, 1}}, 1);

    EXPECT_FALSE(beforeDeletion.isEmpty());
    EXPECT_TRUE(canvas->overloadText("R1").isEmpty());
    EXPECT_TRUE(window->overloadText().isEmpty());
}

TEST_F(MainWindowTests, EditDialogShowsPartDataResolvedFromLibrary)
{
    MockComponentResolver resolver;
    const ComponentDescriptor resistor{
        .id = "resistor",
        .part = Part{.manufacturer = "Yageo", .number = "CFR-25JB", .package = "Axial", .datasheet = "https://example.invalid"},
        .limits = std::vector<Limit>{Limit{.name = "power", .quantity = "power", .maximum = 0.25}}};
    EXPECT_CALL(resolver, resolve("resistor")).WillOnce(Return(resistor));
    ASSERT_NO_FATAL_FAILURE(open(session, resolver));
    QString dialogText;
    QTimer::singleShot(0, window.get(), [&dialogText] { dialogText = collectModalLabelText(); });

    emit canvas->editRequested("R1");

    EXPECT_THAT(dialogText.toStdString(), HasSubstr("CFR-25JB"));
    EXPECT_THAT(dialogText.toStdString(), HasSubstr("250 mW"));
}

QLabel* statusLabelWithText(const QStatusBar* bar, const QString& text)
{
    for (auto* label : bar->findChildren<QLabel*>()) {
        if (label->text() == text) {
            return label;
        }
    }
    return nullptr;
}

TEST_F(MainWindowTests, TickWithoutOverloadEventDoesNotReloadCircuitOrOverloads)
{
    session.changeTo(SimulationState::Running);
    EXPECT_CALL(session, circuit()).Times(0);
    EXPECT_CALL(session, overloads()).Times(0);

    window->tick();

    EXPECT_EQ(window->stateText(), "Running");
}

TEST_F(MainWindowTests, LongOverloadTextLeavesSpaceForErrorInStatusBar)
{
    window->resize(420, 300);
    window->show();
    window->reportError("The simulation failed to converge");
    session.activeOverloads = {Overload{.componentId = "R1",
                                        .name = "very_long_overload_name_exceeding_narrow_status_bar",
                                        .quantity = "power",
                                        .maximum = 0.25,
                                        .highest = 0.5}};
    session.publish(Event::OverloadsChanged);

    QApplication::processEvents();
    window->statusBar()->layout()->activate();

    auto* overloadWidget = statusLabelWithText(window->statusBar(), window->overloadText());
    auto* errorWidget = statusLabelWithText(window->statusBar(), window->errorText());
    ASSERT_NE(overloadWidget, nullptr);
    ASSERT_NE(errorWidget, nullptr);
    EXPECT_EQ(overloadWidget->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
    EXPECT_GT(errorWidget->width(), 50);
}

TEST_F(MainWindowTests, ClearingOverloadsHidesOverloadLabelSoErrorGetsFullWidth)
{
    window->resize(500, 300);
    window->show();
    window->reportError("The simulation failed to converge");
    session.activeOverloads = {
        Overload{.componentId = "R1", .name = "power", .quantity = "power", .maximum = 0.25, .highest = 0.5}};
    session.publish(Event::OverloadsChanged);
    QApplication::processEvents();
    window->statusBar()->layout()->activate();
    auto* overloadWidget = statusLabelWithText(window->statusBar(), window->overloadText());
    auto* errorWidget = statusLabelWithText(window->statusBar(), window->errorText());
    ASSERT_NE(overloadWidget, nullptr);
    ASSERT_NE(errorWidget, nullptr);
    const int widthWithOverload = errorWidget->width();

    session.activeOverloads.clear();
    session.publish(Event::OverloadsChanged);
    QApplication::processEvents();
    window->statusBar()->layout()->activate();

    EXPECT_FALSE(overloadWidget->isVisible());
    EXPECT_GT(errorWidget->width(), widthWithOverload);
}

}
