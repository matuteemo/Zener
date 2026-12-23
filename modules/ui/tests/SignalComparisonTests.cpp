#include <zener/ui/SignalPlot.hpp>

#include <QApplication>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

namespace {

using zener::session::Sample;
using zener::ui::SignalPlot;

const std::vector<Sample> rising{{.time = 0, .value = 0}, {.time = 4, .value = 4}};
const std::vector<Sample> falling{{.time = 0, .value = 4}, {.time = 4, .value = 0}};
const std::vector<Sample> smallRising{{.time = 0, .value = 0}, {.time = 4, .value = 1}};
const std::vector<Sample> risingCurrent{{.time = 0, .value = 0}, {.time = 4, .value = 4e-3}};
const std::vector<Sample> shortRising{{.time = 0, .value = 0}, {.time = 0.5, .value = 4}};
const std::vector<Sample> shortFalling{{.time = 0, .value = 4}, {.time = 0.5, .value = 0}};
const QString longName{"V(V1.positive, S1.1, R12.2, C3.1, Q4.collector, U2.output)"};

class SignalComparisonTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "plot";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        plot.resize(600, 300);
        plot.setSignal("V(input)", "V");
    }

    QImage image() const
    {
        QImage drawn(plot.size(), QImage::Format_RGB32);
        QPainter painter(&drawn);
        plot.draw(painter);
        return drawn;
    }

    QPointF placeOf(Sample sample) const
    {
        const auto place = plot.toView(sample);
        EXPECT_TRUE(place.has_value()) << sample.time << " s, " << sample.value;
        return place.value_or(QPointF{});
    }

    QPointF comparedPlaceOf(Sample sample) const
    {
        const auto place = plot.comparisonToView(sample);
        EXPECT_TRUE(place.has_value()) << sample.time << " s, " << sample.value;
        return place.value_or(QPointF{});
    }

    QRect besideThePlot() const
    {
        const int left = static_cast<int>(plot.plotArea().right()) + 2;
        return {left, 0, plot.width() - left, plot.height()};
    }

    QRect centerOfThePlot() const
    {
        QRect center(0, 0, 160, 40);
        center.moveCenter(plot.plotArea().center().toPoint());
        return center;
    }

    QRect valueArea(int line, const QString& value) const
    {
        const int width = static_cast<int>(QFontMetricsF(plot.font()).horizontalAdvance(value));
        return {static_cast<int>(plot.plotArea().right()) - width, 4 + 20 * line, width, 20};
    }

    SignalPlot plot;
};

TEST_F(SignalComparisonTests, SignalsWithTheSameUnitShareTheScale)
{
    plot.setSamples(smallRising);
    plot.setComparison("V(output)", "V");

    plot.setComparisonSamples(rising);

    const auto own = placeOf({.time = 4, .value = 1});
    const auto compared = comparedPlaceOf({.time = 4, .value = 1});
    EXPECT_NEAR(own.x(), compared.x(), 0.01);
    EXPECT_NEAR(own.y(), compared.y(), 0.01);
    EXPECT_TRUE(plot.plotArea().contains(comparedPlaceOf({.time = 4, .value = 4})));
}

TEST_F(SignalComparisonTests, SignalsWithDifferentUnitsUseTheirOwnScale)
{
    plot.setSamples(rising);
    plot.setComparison("I(R1)", "A");

    plot.setComparisonSamples(risingCurrent);

    EXPECT_NEAR(placeOf(rising.front()).y(), comparedPlaceOf(risingCurrent.front()).y(), 0.01);
    EXPECT_NEAR(placeOf(rising.back()).y(), comparedPlaceOf(risingCurrent.back()).y(), 0.01);
}

TEST_F(SignalComparisonTests, ComparedTraceIsDrawnBetweenItsSamples)
{
    plot.setSamples(rising);
    plot.setComparison("V(output)", "V");
    const auto withoutTrace = image();

    plot.setComparisonSamples(falling);

    const auto between = comparedPlaceOf({.time = 1, .value = 3}).toPoint();
    EXPECT_NE(image().pixel(between), withoutTrace.pixel(between));
}

TEST_F(SignalComparisonTests, EachTraceHasItsOwnColor)
{
    plot.setSamples(rising);
    plot.setComparison("V(output)", "V");

    plot.setComparisonSamples(falling);

    const auto drawn = image();
    const auto own = drawn.pixel(placeOf({.time = 1, .value = 1}).toPoint());
    const auto compared = drawn.pixel(comparedPlaceOf({.time = 1, .value = 3}).toPoint());
    EXPECT_NE(own, compared);
}

TEST_F(SignalComparisonTests, LatestComparedValueIsShownWithItsUnit)
{
    plot.setSamples(rising);
    plot.setComparison("I(R1)", "A");

    plot.setComparisonSamples(risingCurrent);

    EXPECT_EQ(plot.readoutText(), "4 V");
    EXPECT_EQ(plot.comparisonReadoutText(), "4 mA");
}

TEST_F(SignalComparisonTests, RemovedComparisonLeavesTheOriginalGraph)
{
    plot.setSamples(rising);
    const auto original = image();
    plot.setComparison("I(R1)", "A");
    plot.setComparisonSamples(risingCurrent);
    const auto compared = image();

    plot.setComparison({}, {});
    plot.setComparisonSamples({});

    EXPECT_NE(compared, original);
    EXPECT_EQ(image(), original);
    EXPECT_FALSE(plot.comparisonToView(rising.front()).has_value());
}

TEST_F(SignalComparisonTests, OverlappingTracesAreBothVisible)
{
    plot.setSamples(rising);
    plot.setComparison("I(R1)", "A");
    const auto ownOnly = image();

    plot.setComparisonSamples(risingCurrent);

    const auto both = image();
    int ownPixels = 0;
    int comparedPixels = 0;
    for (double time = 0.5; time < 3.5; time += 0.01) {
        const auto place = placeOf({.time = time, .value = time}).toPoint();
        ++(both.pixel(place) == ownOnly.pixel(place) ? ownPixels : comparedPixels);
    }
    EXPECT_GT(ownPixels, 0);
    EXPECT_GT(comparedPixels, 0);
}

TEST_F(SignalComparisonTests, DifferentUnitsShowTheValuesOfTheSecondOneOnTheRight)
{
    plot.setSamples(rising);
    plot.setComparison("I(R1)", "A");
    const auto withoutValues = image().copy(besideThePlot());

    plot.setComparisonSamples(risingCurrent);

    EXPECT_NE(image().copy(besideThePlot()), withoutValues);
}

TEST_F(SignalComparisonTests, OnlyTheComparedSignalWithSamplesShowsNoMessage)
{
    plot.setSamples(shortRising);
    plot.setComparison("V(output)", "V");
    plot.setComparisonSamples(shortFalling);
    const auto withBoth = image().copy(centerOfThePlot());

    plot.setSamples({});

    EXPECT_EQ(image().copy(centerOfThePlot()), withBoth);
}

TEST_F(SignalComparisonTests, OnlyTheComparedSignalWithSamplesKeepsTheSharedAxis)
{
    plot.setSamples(shortRising);
    plot.setComparison("V(output)", "V");
    plot.setComparisonSamples(shortFalling);
    const QRect axis(0, 0, static_cast<int>(plot.plotArea().left()) - 1, plot.height());
    const auto withBoth = image().copy(axis);

    plot.setSamples({});

    EXPECT_EQ(image().copy(axis), withBoth);
}

TEST_F(SignalComparisonTests, LongNameLeavesTheValueReadable)
{
    plot.resize(plot.minimumWidth(), 300);
    plot.setSamples(rising);
    plot.setSignal("V(a)", "V");
    const auto value = valueArea(0, plot.readoutText());
    const auto readable = image().copy(value);

    plot.setSignal(longName, "V");

    EXPECT_EQ(image().copy(value), readable);
}

TEST_F(SignalComparisonTests, LongComparedNameLeavesItsValueReadable)
{
    plot.resize(plot.minimumWidth(), 300);
    plot.setSamples(rising);
    plot.setComparison("V(a)", "V");
    plot.setComparisonSamples(falling);
    const auto value = valueArea(1, plot.comparisonReadoutText());
    const auto readable = image().copy(value);

    plot.setComparison(longName, "V");

    EXPECT_EQ(image().copy(value), readable);
}

}
