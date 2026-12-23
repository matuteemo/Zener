#include <zener/ui/SignalPlot.hpp>

#include <QApplication>
#include <QImage>
#include <QPainter>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using zener::session::Sample;
using zener::ui::SignalPlot;

class SignalPlotTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "plot";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        plot.resize(600, 300);
        plot.setSignal("I(D1)", "A");
    }

    QImage image() const
    {
        QImage drawn(plot.size(), QImage::Format_RGB32);
        drawn.fill(Qt::black);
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

    double middle() const { return plot.plotArea().center().y(); }

    SignalPlot plot;
};

TEST_F(SignalPlotTests, LaterAndLargerSampleIsFurtherRightAndHigher)
{
    const Sample first{.time = 0, .value = 0};
    const Sample last{.time = 4, .value = 12.75e-3};

    plot.setSamples({first, last});

    const auto start = placeOf(first);
    const auto end = placeOf(last);
    EXPECT_GT(end.x(), start.x());
    EXPECT_LT(end.y(), start.y());
    EXPECT_TRUE(plot.plotArea().contains(start));
    EXPECT_TRUE(plot.plotArea().contains(end));
}

TEST_F(SignalPlotTests, PositionsAreProportionalToTimeAndValue)
{
    plot.setSamples({{.time = 0, .value = -2}, {.time = 4, .value = 2}});

    const auto start = placeOf({.time = 0, .value = -2});
    const auto quarter = placeOf({.time = 1, .value = -1});
    const auto end = placeOf({.time = 4, .value = 2});

    EXPECT_NEAR(quarter.x() - start.x(), (end.x() - start.x()) / 4, 0.01);
    EXPECT_NEAR(quarter.y() - start.y(), (end.y() - start.y()) / 4, 0.01);
}

TEST_F(SignalPlotTests, TraceIsDrawnBetweenTwoSamples)
{
    plot.setSamples({{.time = 0, .value = 0}, {.time = 4, .value = 0}});
    const auto flat = image();

    plot.setSamples({{.time = 0, .value = 0}, {.time = 4, .value = 12.75e-3}});

    const auto between = placeOf({.time = 1, .value = 12.75e-3 / 4}).toPoint();
    EXPECT_NE(image().pixel(between), flat.pixel(between));
}

TEST_F(SignalPlotTests, WindowStartsAtZeroAndIsFiveSecondsWide)
{
    plot.setSamples({{.time = 0, .value = 1}, {.time = 2, .value = 2}});

    EXPECT_NEAR(placeOf({.time = 0, .value = 1}).x(), plot.plotArea().left(), 1);
    EXPECT_NEAR(placeOf({.time = 5, .value = 1}).x(), plot.plotArea().right(), 1);
}

TEST_F(SignalPlotTests, WindowFollowsTheLatestFiveSeconds)
{
    plot.setSamples({{.time = 7, .value = 1}, {.time = 12, .value = 2}});

    EXPECT_NEAR(placeOf({.time = 7, .value = 1}).x(), plot.plotArea().left(), 1);
    EXPECT_NEAR(placeOf({.time = 12, .value = 2}).x(), plot.plotArea().right(), 1);
    EXPECT_FALSE(plot.toView({.time = 6.9, .value = 1}).has_value());
}

struct FlatCase {
    std::string name;
    double value;
    double variation;
};

void PrintTo(const FlatCase& flat, std::ostream* output)
{
    *output << flat.name;
}

class FlatSignalPlotTests : public SignalPlotTests, public ::testing::WithParamInterface<FlatCase> {};

TEST_P(FlatSignalPlotTests, EverySampleStaysAtTheVerticalCenter)
{
    const auto [name, value, variation] = GetParam();
    const std::vector<Sample> samples{{.time = 1, .value = value},
                                      {.time = 2, .value = value + variation},
                                      {.time = 3, .value = value - variation}};

    plot.setSamples(samples);

    ASSERT_GT(plot.plotArea().height(), 0);
    for (const auto& sample : samples) {
        EXPECT_NEAR(placeOf(sample).y(), middle(), 1) << sample.time;
    }
}

INSTANTIATE_TEST_SUITE_P(ConstantSignals, FlatSignalPlotTests,
                         ::testing::Values(FlatCase{"FiveVolts", 5, 0}, FlatCase{"Zero", 0, 0},
                                           FlatCase{"NegativeCurrent", -12.75e-3, 0},
                                           FlatCase{"SolverNoise", 1.43388, 5e-10},
                                           FlatCase{"NoiseAroundZero", 0, 4e-13}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(SignalPlotTests, SmallRealVariationUsesTheHeightOfThePlot)
{
    const Sample low{.time = 1, .value = 4.999};
    const Sample high{.time = 2, .value = 5.001};

    plot.setSamples({low, high});

    EXPECT_GT(placeOf(low).y() - placeOf(high).y(), plot.plotArea().height() / 2);
}

TEST_F(SignalPlotTests, NoSamplesDrawAnEmptyPlot)
{
    plot.setSamples({{.time = 0, .value = 0}, {.time = 4, .value = 1}});
    const auto withTrace = image();

    plot.setSamples({});

    EXPECT_NE(image(), withTrace);
    EXPECT_TRUE(plot.samples().empty());
    EXPECT_TRUE(plot.readoutText().isEmpty());
    EXPECT_FALSE(plot.toView({.time = 0, .value = 0}).has_value());
}

struct ReadoutCase {
    std::string name;
    double value;
    const char* unit;
    const char* text;
};

void PrintTo(const ReadoutCase& readout, std::ostream* output)
{
    *output << readout.name;
}

class SignalReadoutTests : public SignalPlotTests, public ::testing::WithParamInterface<ReadoutCase> {};

TEST_P(SignalReadoutTests, LatestValueIsShownWithItsUnit)
{
    const auto& expected = GetParam();
    plot.setSignal("signal", expected.unit);

    plot.setSamples({{.time = 0, .value = 1}, {.time = 1, .value = expected.value}});

    EXPECT_EQ(plot.readoutText().toStdString(), expected.text);
}

INSTANTIATE_TEST_SUITE_P(EveryPrefix, SignalReadoutTests,
                         ::testing::Values(ReadoutCase{"Volts", 5, "V", "5 V"},
                                           ReadoutCase{"RoundedVolts", 1.43388, "V", "1.434 V"},
                                           ReadoutCase{"Milliamperes", 12.75e-3, "A", "12.75 mA"},
                                           ReadoutCase{"NegativeMilliamperes", -12.75e-3, "A", "-12.75 mA"},
                                           ReadoutCase{"Microamperes", 40e-6, "A", "40 µA"},
                                           ReadoutCase{"Nanoamperes", 11e-9, "A", "11 nA"},
                                           ReadoutCase{"Zero", 0, "V", "0 V"},
                                           ReadoutCase{"RoundedToTheNextPrefix", 0.99999, "A", "1 A"},
                                           ReadoutCase{"BelowTheSmallestPrefix", 2e-15, "A", "0 A"}),
                         [](const auto& tested) { return tested.param.name; });

}
