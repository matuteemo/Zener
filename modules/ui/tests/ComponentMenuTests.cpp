#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/library/ComponentLibrary.hpp>
#include <zener/ui/ParameterDialog.hpp>

#include <QLabel>
#include <QMenu>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::NiceMock;
using ::testing::UnorderedElementsAre;
using zener::contracts::Component;
using zener::contracts::PlaceComponent;
using zener::contracts::SimulationState;
using zener::ui::ParameterDialog;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

class ComponentMenuTests : public MainWindowFixture {
protected:
    void SetUp() override { ASSERT_NO_FATAL_FAILURE(open(session)); }

    void TearDown() override { window.reset(); }

    QList<QAction*> actionsOf(const QString& title) const
    {
        for (const auto* menu : window->findChildren<QMenu*>()) {
            if (menu->title() == title) {
                return menu->actions();
            }
        }
        ADD_FAILURE() << "no menu " << title.toStdString();
        return {};
    }

    std::vector<std::string> placedFrom(const QString& title)
    {
        session.executed.clear();
        for (auto* action : actionsOf(title)) {
            action->trigger();
            click(at(-10, 8));
        }
        std::vector<std::string> placed;
        for (const auto& command : session.executed) {
            if (const auto* placement = std::get_if<PlaceComponent>(&command)) {
                placed.push_back(placement->library_id);
            }
        }
        return placed;
    }

    NiceMock<FakeSession> session;
};

TEST_F(ComponentMenuTests, SourcesMenuPlacesEverySource)
{
    const auto placed = placedFrom("Sources");

    EXPECT_THAT(placed, UnorderedElementsAre("dc_source", "ac_source", "pulse_source", "ground"));
}

TEST_F(ComponentMenuTests, SourcesMenuNamesTheKindOfEverySource)
{
    QStringList names;

    for (const auto* action : actionsOf("Sources")) {
        names.append(action->text());
    }

    EXPECT_THAT(names, UnorderedElementsAre("DC source", "AC source", "Pulse source", "Ground"));
}

TEST_F(ComponentMenuTests, PassivesMenuPlacesEveryPassive)
{
    const auto placed = placedFrom("Passives");

    EXPECT_THAT(placed, UnorderedElementsAre("resistor", "capacitor", "inductor", "potentiometer"));
}

TEST_F(ComponentMenuTests, SwitchesMenuPlacesEverySwitch)
{
    const auto placed = placedFrom("Switches");

    EXPECT_THAT(placed, UnorderedElementsAre("switch", "push_button"));
}

TEST_F(ComponentMenuTests, SemiconductorsMenuPlacesEverySemiconductor)
{
    const auto placed = placedFrom("Semiconductors");

    EXPECT_THAT(placed, UnorderedElementsAre("diode", "led", "npn", "pnp", "nmos", "pmos", "op_amp"));
}

TEST_F(ComponentMenuTests, InstrumentsMenuPlacesEveryInstrument)
{
    const auto placed = placedFrom("Instruments");

    EXPECT_THAT(placed, UnorderedElementsAre("oscilloscope", "multimeter"));
}

class ComponentMenuStateTests : public ComponentMenuTests, public ::testing::WithParamInterface<SimulationState> {};

TEST_P(ComponentMenuStateTests, ActiveSimulationDisablesEveryComponent)
{
    session.changeTo(GetParam());

    for (const auto* title : {"Sources", "Passives", "Switches", "Semiconductors", "Instruments"}) {
        for (const auto* action : actionsOf(title)) {
            EXPECT_FALSE(action->isEnabled()) << action->text().toStdString();
        }
    }
}

INSTANTIATE_TEST_SUITE_P(ActiveStates, ComponentMenuStateTests,
                         ::testing::Values(SimulationState::Running, SimulationState::Paused));

class ParameterLabelTests : public ComponentMenuTests, public ::testing::WithParamInterface<std::string> {};

TEST_P(ParameterLabelTests, EveryParameterHasAReadableName)
{
    const zener::library::ComponentLibrary library{ZENER_LIBRARY_DIR};
    const auto descriptor = library.resolve(GetParam());
    ASSERT_TRUE(descriptor.has_value());
    const Component component{.library_id = GetParam(), .reference = "X1", .parameters = descriptor->parameters};

    const ParameterDialog dialog(component);

    const auto labels = dialog.findChildren<QLabel*>();
    EXPECT_EQ(labels.size(), static_cast<qsizetype>(descriptor->parameters.size() + 1));
    for (const auto* label : labels) {
        EXPECT_FALSE(descriptor->parameters.contains(label->text().toStdString())) << label->text().toStdString();
    }
}

INSTANTIATE_TEST_SUITE_P(EveryComponentWithParameters, ParameterLabelTests,
                         ::testing::Values("dc_source", "ac_source", "pulse_source", "resistor", "capacitor",
                                           "inductor", "potentiometer", "switch", "push_button", "diode", "led", "npn",
                                           "pnp", "nmos", "pmos", "op_amp", "oscilloscope", "multimeter"),
                         [](const auto& tested) {
                             std::string name = tested.param;
                             std::erase(name, '_');
                             return name;
                         });

}
