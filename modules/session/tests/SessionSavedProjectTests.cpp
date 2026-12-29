#include "ProjectFixture.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include <unistd.h>

namespace zener::session::samples {

namespace {

namespace fs = std::filesystem;

using ::testing::HasSubstr;
using ::testing::IsEmpty;
using contracts::Circuit;
using contracts::Command;
using contracts::NewProject;
using contracts::OpenProject;
using contracts::SaveProject;
using contracts::StartSimulation;
using contracts::StopSimulation;
using contracts::Undo;

std::string replaced(std::string text, const std::string& from, const std::string& to)
{
    const auto found = text.find(from);
    return found == std::string::npos ? "absent: " + from : text.replace(found, from.size(), to);
}

TEST_F(SavedProjectTests, SaveOverAChangeMadeOutsideIsRejected)
{
    writeText(schematicFile, "changed outside");
    ASSERT_TRUE(accepts(setResistance(330.0)));

    const auto code = codeOf(SaveProject{});

    EXPECT_EQ(code, "project_changed_outside");
    EXPECT_EQ(textOf(schematicFile), "changed outside");
    EXPECT_TRUE(session->project().modified);
}

TEST_F(SavedProjectTests, SaveWithTheOrderReplacesTheChangeMadeOutside)
{
    const auto saved = textOf(schematicFile);
    writeText(schematicFile, "changed outside");

    const auto replacing = codeOf(SaveProject{.replace_outside_changes = true});
    const auto next = codeOf(SaveProject{});

    EXPECT_EQ(replacing, "");
    EXPECT_EQ(textOf(schematicFile), saved);
    EXPECT_EQ(next, "");
}

TEST_F(SavedProjectTests, OpenItsOwnFolderLoadsTheChangeMadeOutside)
{
    writeText(schematicFile, replaced(textOf(schematicFile), "\"resistance\": 220.0", "\"resistance\": 470.0"));

    const auto opening = codeOf(OpenProject{.path = folder.string()});
    const auto saving = codeOf(SaveProject{});

    EXPECT_EQ(opening, "");
    EXPECT_DOUBLE_EQ(session->circuit().components.at(3).parameters.at("resistance"), 470.0);
    EXPECT_EQ(saving, "");
}

TEST_F(SavedProjectTests, SaveWritesAgainADeletedFile)
{
    const auto saved = textOf(schematicFile);
    fs::remove(schematicFile);

    const auto code = codeOf(SaveProject{});

    EXPECT_EQ(code, "");
    EXPECT_EQ(textOf(schematicFile), saved);
}

TEST_F(SavedProjectTests, SaveWithoutPermissionKeepsTheFilesAndTheChanges)
{
    if (geteuid() == 0) {
        GTEST_SKIP() << "the administrator can write in any folder";
    }
    const auto saved = textOf(schematicFile);
    ASSERT_TRUE(accepts(setResistance(330.0)));

    fs::permissions(folder, fs::perms::owner_write, fs::perm_options::remove);
    const auto code = codeOf(SaveProject{});
    fs::permissions(folder, fs::perms::owner_write, fs::perm_options::add);

    EXPECT_EQ(code, "project_unwritable");
    EXPECT_EQ(textOf(schematicFile), saved);
    EXPECT_TRUE(session->project().modified);
}

TEST_F(SavedProjectTests, NewProjectIsEmptyAndKeepsTheSavedFiles)
{
    const auto saved = textOf(schematicFile);

    const auto code = codeOf(NewProject{});

    EXPECT_EQ(code, "");
    EXPECT_EQ(session->circuit(), Circuit{});
    EXPECT_EQ(session->project(), ProjectView{});
    EXPECT_EQ(textOf(schematicFile), saved);
}

TEST_F(SavedProjectTests, OpenProjectLeavesNothingOfThePreviousOne)
{
    const auto saved = session->circuit();
    ASSERT_TRUE(accepts(place(ratedResistor, "R2", "rated_resistor", at(6, -2))));
    ASSERT_TRUE(accepts(StartSimulation{}));
    simulator.overloads = {{.limit = 0, .time = 0.7, .value = 0.3}};
    session->advance();
    ASSERT_TRUE(accepts(StopSimulation{}));

    session->execute(OpenProject{.path = folder.string()});

    EXPECT_EQ(session->circuit(), saved);
    EXPECT_EQ(session->project(), ProjectView{.path = folder.string()});
    EXPECT_THAT(session->overloads(), IsEmpty());
}

TEST_F(SavedProjectTests, UndoToTheSavedStateLeavesNothingToSave)
{
    std::vector<Event> events;
    const auto subscription = record(events);

    session->execute(setResistance(330.0));
    const bool modified = session->project().modified;
    session->execute(Undo{});

    EXPECT_TRUE(modified);
    EXPECT_FALSE(session->project().modified);
    EXPECT_EQ(events, (std::vector<Event>{Event::CircuitChanged, Event::ProjectChanged, Event::CircuitChanged,
                                          Event::ProjectChanged}));
}

TEST_F(SavedProjectTests, MovedWiperHasToBeSaved)
{
    session->execute(moveWiper(0.75));

    EXPECT_TRUE(session->project().modified);
}

TEST_F(SavedProjectTests, OpenProjectOfAnotherSessionIsRejectedUntilItEnds)
{
    const auto other = anotherSession();

    const auto during = codeOfOpening(*other, folder);
    session.reset();
    const auto after = codeOfOpening(*other, folder);

    EXPECT_EQ(during, "project_locked");
    EXPECT_EQ(after, "");
}

TEST_F(SavedProjectTests, LeaveTheProjectEndsItsLock)
{
    const auto other = anotherSession();

    save(otherFolder);
    const auto first = codeOfOpening(*other, folder);
    session->execute(NewProject{});
    const auto second = codeOfOpening(*other, otherFolder);

    EXPECT_EQ(first, "");
    EXPECT_EQ(second, "");
}

TEST_F(SavedProjectTests, OpenIgnoresThePositionOfAMissingComponent)
{
    writeText(settingsFile, replaced(textOf(settingsFile), uuid(switchNumber), uuid(absent)));

    const auto code = codeOf(OpenProject{.path = folder.string()});

    EXPECT_EQ(code, "");
    EXPECT_FALSE(session->simulation().switchClosed.at(uuid(switchNumber)));
}

struct DamagedProject {
    std::string name;
    std::string file;
    std::string from;
    std::string to;
    std::string code;
    std::string cause;
};

std::ostream& operator<<(std::ostream& stream, const DamagedProject& damaged)
{
    return stream << damaged.name;
}

class DamagedProjectTests : public SavedProjectTests, public ::testing::WithParamInterface<DamagedProject> {
protected:
    void damage(const fs::path& file)
    {
        const auto text = textOf(file);
        fs::remove(file);
        if (!GetParam().from.empty()) {
            writeText(file, replaced(text, GetParam().from, GetParam().to));
        }
    }
};

TEST_P(DamagedProjectTests, OpenIsRejectedAndKeepsTheOpenProject)
{
    ASSERT_EQ(save(otherFolder).code, "");
    damage(folder / GetParam().file);
    ASSERT_TRUE(accepts(setResistance(330.0)));
    const auto circuit = session->circuit();
    const auto project = session->project();
    const auto other = anotherSession();

    const auto result = session->execute(OpenProject{.path = folder.string()});

    EXPECT_EQ(result.code, GetParam().code);
    EXPECT_THAT(result.message, HasSubstr(GetParam().cause));
    EXPECT_EQ(session->circuit(), circuit);
    EXPECT_EQ(session->project(), project);
    EXPECT_EQ(codeOfOpening(*other, otherFolder), "project_locked");
    EXPECT_NE(codeOfOpening(*other, folder), "project_locked");
}

INSTANTIATE_TEST_SUITE_P(
    EveryDamage, DamagedProjectTests,
    ::testing::Values(
        DamagedProject{"MissingFile", "schematic.json", "", "", "project_unreadable", "schematic.json"},
        DamagedProject{"UnknownComponent", "schematic.json", "\"library_id\": \"resistor\"",
                       "\"library_id\": \"capacitor\"", "invalid_project", "capacitor"},
        DamagedProject{"SettingOutOfRange", "schematic.json", "\"volts_per_division\": 0.5",
                       "\"volts_per_division\": -1.0", "invalid_project", "volts_per_division"},
        DamagedProject{"WiperOutOfRange", "project.json", "0.25", "1.5", "invalid_project", "RV1"},
        DamagedProject{"LaterFormat", "project.json", "\"format_version\": 1", "\"format_version\": 2",
                       "invalid_project", "format_version"}),
    [](const auto& test) { return test.param.name; });

}

}
