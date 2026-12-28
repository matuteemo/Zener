#include "ProjectFixture.hpp"

#include <gtest/gtest.h>

#include <csignal>
#include <filesystem>
#include <ostream>
#include <string>

#include <sys/wait.h>
#include <unistd.h>

namespace zener::session::samples {

namespace {

using contracts::Command;
using contracts::NewProject;
using contracts::OpenProject;
using contracts::ProjectLocked;
using contracts::SaveProject;

TEST_F(ProjectTests, OpenSavedProjectGivesItsCircuitAndPositions)
{
    ASSERT_EQ(save(folder).code, "");
    ASSERT_TRUE(accepts(setResistance(330.0)));
    ASSERT_EQ(codeOf(SaveProject{}), "");
    const auto circuit = session->circuit();
    const auto controls = session->simulation();
    session.reset();

    const auto opened = anotherSession();
    const auto code = codeOfOpening(*opened, folder);

    EXPECT_EQ(code, "");
    EXPECT_EQ(opened->circuit(), circuit);
    EXPECT_EQ(opened->simulation(), controls);
    EXPECT_EQ(opened->project(), ProjectView{.path = folder.string()});
}

TEST_F(ProjectTests, SaveToAFolderWithOtherContentIsRejected)
{
    std::filesystem::create_directory(folder);
    writeText(schematicFile, "another circuit");

    const auto code = save(folder).code;

    EXPECT_EQ(code, "project_exists");
    EXPECT_EQ(textOf(schematicFile), "another circuit");
    EXPECT_EQ(session->project().path, std::nullopt);
}

TEST_F(ProjectTests, TakeAsInitialStateLeavesNothingToUndoOrToSave)
{
    const auto circuit = session->circuit();

    session->takeAsInitialState();

    EXPECT_EQ(session->project(), ProjectView{});
    EXPECT_EQ(session->circuit(), circuit);
}

struct Replacement {
    std::string name;
    Command command;
};

std::ostream& operator<<(std::ostream& stream, const Replacement& replacement)
{
    return stream << replacement.name;
}

class ReplacementDuringARunTests : public ProjectTests, public ::testing::WithParamInterface<Replacement> {};

TEST_P(ReplacementDuringARunTests, ExecuteIsRejectedWithoutChanges)
{
    ASSERT_NO_FATAL_FAILURE(reach(SimulationState::Running));
    const auto circuit = session->circuit();

    const auto code = codeOf(GetParam().command);

    EXPECT_EQ(code, "simulation_active");
    EXPECT_EQ(session->circuit(), circuit);
}

INSTANTIATE_TEST_SUITE_P(EveryReplacement, ReplacementDuringARunTests,
                         ::testing::Values(Replacement{"NewProject", NewProject{}},
                                           Replacement{"OpenProject", OpenProject{.path = "/absent"}}),
                         [](const auto& test) { return test.param.name; });

TEST(FileProjectStoreTests, LockEndsWhenItsProcessIsKilled)
{
    const TemporaryFolder temporary;
    FileProjectStore store;
    int ready[2]{};
    ASSERT_EQ(pipe(ready), 0);
    const auto child = fork();
    if (child == 0) {
        const auto lock = store.lock(temporary.path.string());
        [[maybe_unused]] const auto written = write(ready[1], "x", 1);
        pause();
    }
    char signal{};
    ASSERT_EQ(read(ready[0], &signal, 1), 1);

    EXPECT_THROW((void)store.lock(temporary.path.string()), ProjectLocked);
    kill(child, SIGKILL);
    waitpid(child, nullptr, 0);

    EXPECT_NO_THROW((void)store.lock(temporary.path.string()));
}

}

}
