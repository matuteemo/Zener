#include "InstrumentFixture.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace zener::session::samples {

namespace {

using contracts::AddWire;
using contracts::ChannelSource;
using contracts::Circuit;
using contracts::DeleteElements;
using contracts::MoveElements;
using contracts::PlaceProbe;
using contracts::Redo;
using contracts::SetParameters;
using contracts::SetWiper;
using contracts::StartSimulation;
using contracts::StopSimulation;
using contracts::Undo;

constexpr int potentiometer = added;
constexpr int probe = 21;
constexpr int looseWire = 22;

SetParameters setResistance(double value)
{
    return {.component_id = uuid(resistor), .parameters = {{"resistance", value}}};
}

const AddWire addLooseWire{.id = uuid(looseWire), .points = {at(20, 0), at(21, 0)}};
const MoveElements moveLed{.element_ids = {uuid(led)}, .offset = at(0, 1)};

class SessionHistoryTests : public InstrumentSessionTests {
protected:
    std::string codeOf(const contracts::Command& command) { return session->execute(command).code; }

    void placePotentiometerAt(double position)
    {
        ASSERT_TRUE(accepts(place(potentiometer, "RV1", "potentiometer", at(0, 20))));
        ASSERT_TRUE(accepts(SetWiper{.component_id = uuid(potentiometer), .position = position}));
    }

    std::optional<double> wiperPosition() const
    {
        const auto positions = session->simulation().wiperPosition;
        const auto found = positions.find(uuid(potentiometer));
        return found == positions.end() ? std::nullopt : std::optional{found->second};
    }
};

TEST_F(SessionHistoryTests, UndoDeletionBringsBackEveryElementAndTheSourceOfTheChannel)
{
    ASSERT_TRUE(configure([](auto& settings) {
                    settings.channel_1.source = ChannelSource{.component_id = uuid(resistor)};
                }).ok());
    const auto before = session->circuit();
    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(resistor), uuid(returnWire)}}));

    const auto code = codeOf(Undo{});

    EXPECT_EQ(code, "");
    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionHistoryTests, UndoAndRedoGoThroughTheSameCircuits)
{
    const std::vector<contracts::Command> changes{moveLed, setResistance(330.0), addLooseWire};
    const std::vector<contracts::Command> steps{Undo{}, Undo{}, Undo{}, Redo{}, Redo{}, Redo{}};
    std::vector<Circuit> made{session->circuit()};
    for (const contracts::Command& command : changes) {
        ASSERT_TRUE(accepts(command));
        made.push_back(session->circuit());
    }

    std::vector<Circuit> seen;
    for (const contracts::Command& command : steps) {
        session->execute(command);
        seen.push_back(session->circuit());
    }

    EXPECT_EQ(seen, (std::vector<Circuit>{made[2], made[1], made[0], made[1], made[2], made[3]}));
}

TEST_F(SessionHistoryTests, RedoAfterAnotherChangeIsRejected)
{
    ASSERT_TRUE(accepts(moveLed));
    session->execute(Undo{});
    ASSERT_TRUE(accepts(addLooseWire));
    const auto before = session->circuit();

    const auto code = codeOf(Redo{});

    EXPECT_EQ(code, "nothing_to_redo");
    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionHistoryTests, UndoSkipsWhatDoesNotChangeTheCircuit)
{
    const auto before = session->circuit();
    ASSERT_TRUE(accepts(MoveElements{.element_ids = {uuid(oscilloscope)}, .offset = at(0, 1)}));
    ASSERT_TRUE(accepts(setSwitch(true)));
    ASSERT_TRUE(accepts(setResistance(220.0)));
    ASSERT_FALSE(accepts(setResistance(-1.0)));
    ASSERT_TRUE(accepts(StartSimulation{}));
    ASSERT_TRUE(accepts(StopSimulation{}));

    session->execute(Undo{});

    EXPECT_EQ(session->circuit(), before);
    EXPECT_TRUE(session->simulation().switchClosed.at(uuid(switchNumber)));
}

TEST_F(SessionHistoryTests, UndoRevertsConsecutiveSettingsOfAnInstrumentTogether)
{
    ASSERT_TRUE(accepts(addLooseWire));
    const auto before = session->circuit();
    for (const double scale : {0.5, 2.0, 5.0}) {
        ASSERT_TRUE(configure([&](auto& settings) { settings.channel_1.volts_per_division = scale; }).ok());
    }

    session->execute(Undo{});

    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionHistoryTests, UndoSkipsSettingsThatReturnToTheirValue)
{
    const auto before = session->circuit();
    ASSERT_TRUE(accepts(addLooseWire));
    for (const double scale : {2.0, instruments::defaultOscilloscope().channel_1.volts_per_division}) {
        ASSERT_TRUE(configure([&](auto& settings) { settings.channel_1.volts_per_division = scale; }).ok());
    }

    session->execute(Undo{});

    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionHistoryTests, UndoDeletionBringsBackThePositionsOfTheControls)
{
    ASSERT_NO_FATAL_FAILURE(placePotentiometerAt(0.25));
    ASSERT_TRUE(accepts(setSwitch(true)));
    ASSERT_TRUE(accepts(DeleteElements{.element_ids = {uuid(potentiometer), uuid(switchNumber)}}));

    session->execute(Undo{});

    EXPECT_DOUBLE_EQ(wiperPosition().value_or(0.0), 0.25);
    EXPECT_TRUE(session->simulation().switchClosed[uuid(switchNumber)]);
}

TEST_F(SessionHistoryTests, RedoPlacementBringsBackThePositionMovedAfterIt)
{
    ASSERT_NO_FATAL_FAILURE(placePotentiometerAt(0.25));

    session->execute(Undo{});
    const auto undone = wiperPosition();
    session->execute(Redo{});

    EXPECT_EQ(undone, std::nullopt);
    EXPECT_DOUBLE_EQ(wiperPosition().value_or(0.0), 0.25);
}

TEST_F(SessionHistoryTests, UndoDuringARunIsRejectedUntilItStops)
{
    const auto before = session->circuit();
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    ASSERT_TRUE(accepts(PlaceProbe{.id = uuid(probe), .reference = "TP1", .position = at(8, -2)}));

    const auto during = codeOf(Undo{});
    session->execute(StopSimulation{});
    const auto stopped = codeOf(Undo{});

    EXPECT_EQ(during, "simulation_active");
    EXPECT_EQ(stopped, "");
    EXPECT_EQ(session->circuit(), before);
}

TEST_F(SessionHistoryTests, UndoReachesTheLastHundredChanges)
{
    for (int change = 1; change <= 101; ++change) {
        ASSERT_TRUE(accepts(setResistance(1000.0 + change)));
    }

    int undone = 0;
    auto code = codeOf(Undo{});
    for (; code.empty(); code = codeOf(Undo{})) {
        ++undone;
    }

    EXPECT_EQ(undone, 100);
    EXPECT_EQ(code, "nothing_to_undo");
}

TEST_F(SessionHistoryTests, UndoPublishesTheProjectOnlyWhenItsValueChanges)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    session->execute(Undo{});
    session->execute(Undo{});

    EXPECT_EQ(events, (std::vector<Event>{Event::CircuitChanged, Event::ProjectChanged, Event::CircuitChanged}));
    EXPECT_EQ(session->project(), (ProjectView{.modified = true, .canUndo = true, .canRedo = true}));
}

}

}
