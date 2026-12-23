#include <zener/ui/SignalPlot.hpp>

#include <QApplication>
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

}
