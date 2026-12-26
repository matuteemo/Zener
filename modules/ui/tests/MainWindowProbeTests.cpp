#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/ui/HelpDialog.hpp>
#include <zener/ui/OscilloscopePanel.hpp>
#include <zener/ui/RotaryKnob.hpp>
#include <zener/ui/UiIcons.hpp>

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::UnorderedElementsAre;
using zener::contracts::DeleteElements;
using zener::contracts::OscilloscopeSettings;
using zener::contracts::PlaceProbe;
using zener::contracts::Point;
using zener::contracts::Probe;
using zener::contracts::SetProbeLabel;
using zener::contracts::SimulationState;
using zener::instruments::defaultOscilloscope;
using zener::instruments::OscilloscopeView;
using zener::session::ChannelSpectra;
using zener::session::Event;
using zener::ui::HelpDialog;
using zener::ui::OscilloscopePanel;
using zener::ui::RotaryKnob;
using zener::ui::ToolbarIcon;
using zener::ui::toolbarIcon;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

constexpr int iconSampleSize = 24;

QImage renderIcon(ToolbarIcon kind)
{
    return toolbarIcon(kind).pixmap(iconSampleSize, iconSampleSize).toImage().convertToFormat(QImage::Format_ARGB32);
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

class MainWindowProbeTests : public MainWindowFixture {
protected:
    void SetUp() override
    {
        scopeSettings = defaultOscilloscope();
        scopeView = {.start = 0.0, .end = 0.01, .triggerTime = 0.005, .sampleRate = 50e3};
        session.shownCircuit.components.push_back(
            {.id = "XSC1",
             .library_id = "oscilloscope",
             .reference = "XSC1",
             .position = at(-6, 8),
             .parameters = {{"input_resistance", 1e7}},
             .pins = {{.name = "channel_1", .position = at(-9, 7)},
                      {.name = "channel_2", .position = at(-9, 9)},
                      {.name = "reference", .position = at(-6, 11)}}});
        session.shownCircuit.components.push_back(
            {.id = "Q1",
             .library_id = "npn",
             .reference = "Q1",
             .position = at(6, 8),
             .pins = {{.name = "base", .position = at(4, 8)},
                      {.name = "collector", .position = at(7, 6)},
                      {.name = "emitter", .position = at(7, 10)}}});
        session.shownNets.componentPins.push_back({10, 11, 1});
        session.shownNets.componentPins.push_back({12, 13, 14});
        ON_CALL(session, oscilloscopeSettings("XSC1")).WillByDefault([this](const std::string&) {
            return scopeSettings;
        });
        ON_CALL(session, oscilloscopeView("XSC1", _)).WillByDefault([this](const std::string&, std::size_t) {
            return scopeView;
        });
        ON_CALL(session, oscilloscopeSpectra("XSC1")).WillByDefault([this](const std::string&) {
            return scopeSpectra;
        });
        ASSERT_NO_FATAL_FAILURE(open(session));
    }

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

    void addProbe(Probe probe, std::optional<std::size_t> net)
    {
        if (!session.shownCircuit.probes) {
            session.shownCircuit.probes.emplace();
        }
        session.shownCircuit.probes->push_back(std::move(probe));
        session.shownNets.probes.push_back(net);
        session.publish(Event::CircuitChanged);
    }

    void doubleClick(Point point)
    {
        const auto position = canvas->toView(point);
        QMouseEvent press(QEvent::MouseButtonDblClick, position, canvas->mapToGlobal(position), Qt::LeftButton,
                          Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, position, canvas->mapToGlobal(position), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(canvas, &press);
        QCoreApplication::sendEvent(canvas, &release);
    }

    NiceMock<FakeSession> session;
    OscilloscopeSettings scopeSettings;
    OscilloscopeView scopeView;
    ChannelSpectra scopeSpectra{};
};

struct ActiveSimulationCase {
    std::string name;
    SimulationState state;
};

void PrintTo(const ActiveSimulationCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class ActiveProbeControlTests : public MainWindowProbeTests,
                                public ::testing::WithParamInterface<ActiveSimulationCase> {};

TEST_P(ActiveProbeControlTests, ProbeControlsStayEnabledWhileLibraryEntriesDisable)
{
    auto* voltageAction = actionNamed("Voltage probe");
    auto* currentAction = actionNamed("Current probe");
    auto* resistorAction = actionNamed("Resistor");
    ASSERT_NE(voltageAction, nullptr);
    ASSERT_NE(currentAction, nullptr);
    ASSERT_NE(resistorAction, nullptr);

    session.changeTo(GetParam().state);

    EXPECT_TRUE(voltageAction->isEnabled());
    EXPECT_TRUE(currentAction->isEnabled());
    EXPECT_FALSE(resistorAction->isEnabled());
}

INSTANTIATE_TEST_SUITE_P(ActiveStates, ActiveProbeControlTests,
                         ::testing::Values(ActiveSimulationCase{"Running", SimulationState::Running},
                                           ActiveSimulationCase{"Paused", SimulationState::Paused}),
                         [](const auto& tested) { return tested.param.name; });

struct UnchangedDialogCase {
    std::string name;
    bool accept;
};

void PrintTo(const UnchangedDialogCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class UnchangedProbeLabelTests : public MainWindowProbeTests,
                                 public ::testing::WithParamInterface<UnchangedDialogCase> {};

TEST_P(UnchangedProbeLabelTests, DialogWithoutChangeEmitsNothing)
{
    addProbe({.id = "P1", .reference = "TP1", .label = "V_out", .position = at(12, 0)}, 1);
    bool dialogOpened = false;
    const bool accept = GetParam().accept;
    QTimer::singleShot(0, window.get(), [&dialogOpened, accept] {
        if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
            dialogOpened = true;
            accept ? dialog->accept() : dialog->reject();
        }
    });

    doubleClick(at(12, 0));

    EXPECT_TRUE(dialogOpened);
    EXPECT_TRUE(session.executed.empty());
}

INSTANTIATE_TEST_SUITE_P(NoChangeOutcomes, UnchangedProbeLabelTests,
                         ::testing::Values(UnchangedDialogCase{"Canceled", false},
                                           UnchangedDialogCase{"SameLabelAccepted", true}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(MainWindowProbeTests, ProbeControlsHaveDistinctNonBlankIcons)
{
    auto* voltageAction = actionNamed("Voltage probe");
    auto* currentAction = actionNamed("Current probe");
    ASSERT_NE(voltageAction, nullptr);
    ASSERT_NE(currentAction, nullptr);

    const auto voltageImage = renderIcon(ToolbarIcon::VoltageProbe);
    const auto currentImage = renderIcon(ToolbarIcon::CurrentProbe);

    EXPECT_FALSE(voltageAction->icon().isNull());
    EXPECT_FALSE(currentAction->icon().isNull());
    EXPECT_FALSE(isBlank(voltageImage));
    EXPECT_FALSE(isBlank(currentImage));
    EXPECT_NE(voltageImage, currentImage);
}

TEST_F(MainWindowProbeTests, PlacingVoltageProbeFromWindowEmitsPlaceProbeOnWire)
{
    session.changeTo(SimulationState::Running);

    trigger("Voltage probe");
    click(at(12, 0));

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<PlaceProbe>(session.executed.front()));
    EXPECT_EQ(std::get<PlaceProbe>(session.executed.front()).position, at(12, 0));
}

TEST_F(MainWindowProbeTests, CurrentProbeOnTransistorPinShowsWindowErrorWithoutCommand)
{
    trigger("Current probe");

    click(at(4, 8));

    EXPECT_TRUE(session.executed.empty());
    EXPECT_THAT(window->errorText().toLower().toStdString(), HasSubstr("two pins"));
}

TEST_F(MainWindowProbeTests, DoubleClickingProbeDuringRunEditsItsLabel)
{
    addProbe({.id = "P1", .reference = "TP1", .position = at(12, 0)}, 1);
    session.changeTo(SimulationState::Running);
    QTimer::singleShot(0, window.get(), [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(dialog, nullptr);
        auto* field = dialog->findChild<QLineEdit*>();
        ASSERT_NE(field, nullptr);
        field->setText("V_out");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });

    doubleClick(at(12, 0));

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<SetProbeLabel>(session.executed.front()));
    EXPECT_EQ(std::get<SetProbeLabel>(session.executed.front()), (SetProbeLabel{.probe_id = "P1", .label = "V_out"}));
}

TEST_F(MainWindowProbeTests, RejectedProbeLabelShowsErrorInWindow)
{
    addProbe({.id = "P1", .reference = "TP1", .position = at(12, 0)}, 1);
    session.nextResult = {.code = "invalid_probe", .message = "another probe has the name 'V_out'"};
    QTimer::singleShot(0, window.get(), [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(dialog, nullptr);
        auto* field = dialog->findChild<QLineEdit*>();
        ASSERT_NE(field, nullptr);
        field->setText("V_out");
        dialog->accept();
    });

    doubleClick(at(12, 0));

    EXPECT_THAT(window->errorText().toStdString(), HasSubstr("another probe has the name 'V_out'"));
}

TEST_F(MainWindowProbeTests, CircuitChangedDuringRunKeepsMainGraphAndRefreshesOpenOscilloscopePanel)
{
    addProbe({.id = "P1", .reference = "TP1", .position = at(12, 0)}, 1);
    session.voltages[4] = {{.time = 0.0, .value = 0.0}, {.time = 1.0, .value = 4.5}};
    session.changeTo(SimulationState::Running);
    choose("V(S1.2, R1.1)");
    emit canvas->editRequested("XSC1");
    auto* scope = window->findChild<OscilloscopePanel*>();
    ASSERT_NE(scope, nullptr);
    scopeSettings.channel_1.volts_per_division = 5.0;

    session.shownCircuit.probes->front().position = at(12, 2);
    session.publish(Event::CircuitChanged);

    EXPECT_EQ(selector->currentText(), "V(S1.2, R1.1)");
    EXPECT_EQ(plot->samples(), session.voltages[4]);
    EXPECT_TRUE(scope->isVisible());
    const auto* knob = scope->findChild<RotaryKnob*>("ch1_volts_per_division");
    ASSERT_NE(knob, nullptr);
    EXPECT_DOUBLE_EQ(knob->value(), 5.0);
}

TEST_F(MainWindowProbeTests, ClearDeletesProbesAlongWithComponentsAndWires)
{
    addProbe({.id = "P1", .reference = "TP1", .position = at(12, 0)}, 1);

    trigger("Clear");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<DeleteElements>(session.executed.front()));
    EXPECT_THAT(std::get<DeleteElements>(session.executed.front()).element_ids,
                UnorderedElementsAre("V1", "GND1", "S1", "R1", "D1", "XSC1", "Q1", "W1", "P1"));
}

TEST_F(MainWindowProbeTests, HelpDialogMentionsProbes)
{
    trigger("Help");

    auto* dialog = window->findChild<HelpDialog*>();
    ASSERT_NE(dialog, nullptr);
    const auto* text = dialog->findChild<QLabel*>();
    ASSERT_NE(text, nullptr);
    EXPECT_THAT(text->text().toLower().toStdString(), HasSubstr("probe"));
}

}
