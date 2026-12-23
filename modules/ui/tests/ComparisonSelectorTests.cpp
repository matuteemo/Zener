#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <QLabel>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace {

using ::testing::NiceMock;
using zener::contracts::SimulationState;
using zener::session::Sample;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

const std::vector<Sample> sourceHistory{{.time = 0, .value = 5}, {.time = 1, .value = 5}};
const std::vector<Sample> middleHistory{{.time = 0, .value = 5}, {.time = 1, .value = 4.8}};
const std::vector<Sample> ledHistory{{.time = 0, .value = 0}, {.time = 1, .value = 12.75e-3}};

class ComparisonSelectorTests : public MainWindowFixture {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(open(session));
        comparison = window->findChild<QComboBox*>("comparison");
        ASSERT_NE(comparison, nullptr);
        session.voltages[0] = sourceHistory;
        session.currents["D1"] = ledHistory;
    }

    void TearDown() override { window.reset(); }

    void compareWith(const QString& signal)
    {
        const int index = comparison->findText(signal);
        ASSERT_GE(index, 0) << signal.toStdString();
        comparison->setFocus();
        comparison->setCurrentIndex(index);
        emit comparison->activated(index);
    }

    NiceMock<FakeSession> session;
    QComboBox* comparison{nullptr};
};

TEST_F(ComparisonSelectorTests, OffersTheSameSignals)
{
    QStringList offered;

    for (int index = 0; index < comparison->count(); ++index) {
        offered.append(comparison->itemText(index));
    }

    EXPECT_GT(offered.size(), 1);
    EXPECT_EQ(offered, choices());
}

TEST_F(ComparisonSelectorTests, BothSignalsArePlotted)
{
    session.changeTo(SimulationState::Running);
    choose("V(V1.positive, S1.1)");

    compareWith("I(D1)");
    window->tick();

    EXPECT_EQ(plot->samples(), sourceHistory);
    EXPECT_EQ(plot->comparisonSamples(), ledHistory);
    EXPECT_EQ(plot->comparisonReadoutText(), "12.75 mA");
}

TEST_F(ComparisonSelectorTests, NoneRemovesOnlyTheComparedSignal)
{
    session.changeTo(SimulationState::Running);
    choose("V(V1.positive, S1.1)");
    compareWith("I(D1)");
    const auto before = plot->comparisonSamples();

    compareWith("None");

    EXPECT_EQ(before, ledHistory);
    EXPECT_TRUE(plot->comparisonSamples().empty());
    EXPECT_EQ(plot->samples(), sourceHistory);
}

TEST_F(ComparisonSelectorTests, ComparisonNeedsAMainSignal)
{
    session.changeTo(SimulationState::Running);
    const bool enabledAtTheStart = comparison->isEnabled();
    choose("V(V1.positive, S1.1)");
    const bool enabledWithASignal = comparison->isEnabled();
    compareWith("I(D1)");

    choose("None");

    EXPECT_FALSE(enabledAtTheStart);
    EXPECT_TRUE(enabledWithASignal);
    EXPECT_FALSE(comparison->isEnabled());
    EXPECT_TRUE(plot->comparisonSamples().empty());
}

TEST_F(ComparisonSelectorTests, StopEmptiesTheComparedSignalAndKeepsItChosen)
{
    session.changeTo(SimulationState::Running);
    choose("V(V1.positive, S1.1)");
    compareWith("I(D1)");
    const auto before = plot->comparisonSamples();

    session.currents.clear();
    session.changeTo(SimulationState::Stopped);

    EXPECT_EQ(before, ledHistory);
    EXPECT_TRUE(plot->comparisonSamples().empty());
    EXPECT_EQ(comparison->currentText(), "I(D1)");
}

TEST_F(ComparisonSelectorTests, ComparedNetIsKeptWhenAnEarlierComponentIsDeleted)
{
    choose("I(D1)");
    compareWith("V(S1.2, R1.1)");
    session.voltages[2] = middleHistory;

    session.removeComponent("V1", {{0}, {1, 2}, {2, 4}, {4, 0}}, 0);
    session.changeTo(SimulationState::Running);
    window->tick();

    EXPECT_EQ(comparison->currentText(), "V(S1.2, R1.1)");
    EXPECT_EQ(plot->comparisonSamples(), middleHistory);
}

TEST_F(ComparisonSelectorTests, NoMainSignalForgetsTheComparison)
{
    session.changeTo(SimulationState::Running);
    choose("V(V1.positive, S1.1)");
    compareWith("I(D1)");

    choose("None");
    const auto whileDisabled = comparison->currentText();
    choose("V(V1.positive, S1.1)");

    EXPECT_EQ(whileDisabled, "None");
    EXPECT_EQ(comparison->currentText(), "None");
    EXPECT_TRUE(plot->comparisonSamples().empty());
}

TEST_F(ComparisonSelectorTests, DeletedMainSignalForgetsTheComparison)
{
    choose("I(V1)");
    compareWith("I(D1)");

    session.removeComponent("V1", {{0}, {1, 2}, {2, 4}, {4, 0}}, 0);

    EXPECT_EQ(selector->currentText(), "None");
    EXPECT_EQ(comparison->currentText(), "None");
    EXPECT_FALSE(comparison->isEnabled());
}

TEST_F(ComparisonSelectorTests, PauseKeepsBothSignals)
{
    session.changeTo(SimulationState::Running);
    choose("V(V1.positive, S1.1)");
    compareWith("I(D1)");

    session.changeTo(SimulationState::Paused);
    window->tick();

    EXPECT_EQ(plot->samples(), sourceHistory);
    EXPECT_EQ(plot->comparisonSamples(), ledHistory);
    EXPECT_EQ(comparison->currentText(), "I(D1)");
}

TEST_F(ComparisonSelectorTests, MainSelectorHasItsOwnLabel)
{
    const auto labels = window->findChildren<QLabel*>();

    const auto label = std::ranges::find(labels, QString("Signal"), &QLabel::text);

    ASSERT_NE(label, labels.end());
    EXPECT_EQ((*label)->buddy(), selector);
}

TEST_F(ComparisonSelectorTests, FocusReturnsToTheCanvas)
{
    choose("V(V1.positive, S1.1)");

    compareWith("I(D1)");

    EXPECT_EQ(window->focusWidget(), canvas);
}

}
