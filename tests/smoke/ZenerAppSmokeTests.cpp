#include <QProcess>
#include <QString>
#include <QStringList>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>
#include <string>

namespace {

using ::testing::HasSubstr;

constexpr int patienceMilliseconds = 20000;
constexpr auto missingPath = "/nonexistent/zener-startup-file";

struct Outcome {
    bool ended;
    int exitCode;
    std::string errors;
};

Outcome runZener(const QStringList& options)
{
    QProcess process;
    process.start(ZENER_APP_PATH, QStringList{"--quit-after-startup"} + options);
    const bool ended = process.waitForFinished(patienceMilliseconds) && process.exitStatus() == QProcess::NormalExit;
    return {.ended = ended,
            .exitCode = process.exitCode(),
            .errors = process.readAllStandardError().toStdString()};
}

TEST(ZenerAppSmokeTests, StartsWithItsOwnFiles)
{
    const auto outcome = runZener({});

    EXPECT_TRUE(outcome.ended) << outcome.errors;
    EXPECT_EQ(outcome.exitCode, 0) << outcome.errors;
}

struct MissingFile {
    std::string name;
    const char* option;
};

void PrintTo(const MissingFile& missing, std::ostream* output)
{
    *output << missing.name;
}

class MissingFileSmokeTests : public ::testing::TestWithParam<MissingFile> {};

TEST_P(MissingFileSmokeTests, MissingFileIsNamedInTheError)
{
    const auto outcome = runZener({GetParam().option, missingPath});

    EXPECT_TRUE(outcome.ended) << outcome.errors;
    EXPECT_NE(outcome.exitCode, 0);
    EXPECT_THAT(outcome.errors, HasSubstr(missingPath));
}

INSTANTIATE_TEST_SUITE_P(EveryStartupFile, MissingFileSmokeTests,
                         ::testing::Values(MissingFile{"Library", "--library"}, MissingFile{"Circuit", "--circuit"},
                                           MissingFile{"Worker", "--worker"}),
                         [](const auto& tested) { return tested.param.name; });

}
