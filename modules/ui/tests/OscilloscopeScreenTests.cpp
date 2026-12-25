#include <zener/instruments/Settings.hpp>
#include <zener/ui/OscilloscopeScreen.hpp>
#include <zener/ui/SpectrumPlot.hpp>

#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace {

using ::testing::HasSubstr;
using zener::contracts::ChannelSource;
using zener::contracts::OscilloscopeSettings;
using zener::instruments::Column;
using zener::instruments::defaultOscilloscope;
using zener::instruments::OscilloscopeView;
using zener::ui::OscilloscopeScreen;
using zener::ui::SpectrumPlot;

class OscilloscopeScreenTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "oscilloscope_screen";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        settings = defaultOscilloscope();
        view = {.start = 0.0, .end = 0.01, .triggerTime = 0.005, .sampleRate = 50e3};
        screen = std::make_unique<OscilloscopeScreen>();
        screen->resize(640, 360);
        screen->setSettings(settings);
        screen->setView(view);
    }

    static QImage renderScreen(const OscilloscopeScreen& target)
    {
        QImage image(target.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        target.draw(painter);
        return image;
    }

    static QImage renderPlot(const SpectrumPlot& target)
    {
        QImage image(target.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        target.draw(painter);
        return image;
    }

    OscilloscopeSettings settings;
    OscilloscopeView view;
    std::unique_ptr<OscilloscopeScreen> screen;
};

TEST_F(OscilloscopeScreenTests, DrawsDarkMatteSlateBackgroundAndNonNeonTraces)
{
    view.channels[0].columns = std::vector<std::optional<Column>>(300, Column{.lowest = 1.0, .highest = 1.0});
    screen->setStatsVisible(false);
    screen->setView(view);

    const auto image = renderScreen(*screen);
    const auto background = image.pixelColor(QPoint(2, 2));
    const auto tracePoint = screen->toView(0, 0.005, 1.0);
    ASSERT_TRUE(tracePoint.has_value());
    const auto traceColor = image.pixelColor(tracePoint->toPoint());

    EXPECT_LT(background.lightness(), 60);
    EXPECT_LT(background.saturation(), 60);
    EXPECT_NE(traceColor, background);
    EXPECT_LT(traceColor.saturation(), 190);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotUsesMatchingDarkMatteBackground)
{
    SpectrumPlot plot;
    plot.resize(520, 180);
    QImage image(plot.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    plot.draw(painter);
    const auto background = image.pixelColor(QPoint(2, 2));

    EXPECT_LT(background.lightness(), 60);
    EXPECT_LT(background.saturation(), 60);
}

TEST_F(OscilloscopeScreenTests, StatsOverlayFormatsAllSixMetricsWithChannelUnit)
{
    settings.channel_2.source = ChannelSource{.component_id = "R1", .pin = std::nullopt};
    view.channels[0].metrics = {.rms = 0.707,
                                .alternatingRms = 0.707,
                                .mean = 0.0,
                                .minimum = -1.0,
                                .maximum = 1.0,
                                .peakToPeak = 2.0,
                                .frequency = 1000.0,
                                .period = 0.001};
    view.channels[1].metrics = {.rms = 7.07e-3,
                                .alternatingRms = 7.07e-3,
                                .mean = 0.0,
                                .minimum = -10e-3,
                                .maximum = 10e-3,
                                .peakToPeak = 20e-3,
                                .frequency = 500.0,
                                .period = 0.002};

    screen->setSettings(settings);
    screen->setView(view);
    const auto ch1 = screen->statsOverlayText(0).toStdString();
    const auto ch2 = screen->statsOverlayText(1).toStdString();

    EXPECT_THAT(ch1, HasSubstr("Vpp"));
    EXPECT_THAT(ch1, HasSubstr("2 V"));
    EXPECT_THAT(ch1, HasSubstr("RMS"));
    EXPECT_THAT(ch1, HasSubstr("707 mV"));
    EXPECT_THAT(ch1, HasSubstr("Min"));
    EXPECT_THAT(ch1, HasSubstr("-1 V"));
    EXPECT_THAT(ch1, HasSubstr("Max"));
    EXPECT_THAT(ch1, HasSubstr("1 V"));
    EXPECT_THAT(ch1, HasSubstr("Mean"));
    EXPECT_THAT(ch1, HasSubstr("0 V"));
    EXPECT_THAT(ch1, HasSubstr("1 kHz"));
    EXPECT_THAT(ch2, HasSubstr("20 mA"));
    EXPECT_THAT(ch2, HasSubstr("500 Hz"));
}

TEST_F(OscilloscopeScreenTests, StatsOverlayAnchorsInTopRightOfPlotAreaAndTogglesVisibility)
{
    const auto area = screen->plotArea();

    const bool initiallyVisible = screen->statsVisible();
    const auto shownRect = screen->statsOverlayRect();
    screen->setStatsVisible(false);
    const auto hiddenRect = screen->statsOverlayRect();

    EXPECT_TRUE(initiallyVisible);
    EXPECT_FALSE(shownRect.isEmpty());
    EXPECT_GT(shownRect.left(), area.center().x());
    EXPECT_LT(shownRect.top(), area.center().y());
    EXPECT_LE(shownRect.right(), area.right());
    EXPECT_GE(shownRect.top(), area.top());
    EXPECT_FALSE(screen->statsVisible());
    EXPECT_TRUE(hiddenRect.isEmpty());
}

TEST_F(OscilloscopeScreenTests, CursorsRemainDraggableWhileStatsOverlayIsVisible)
{
    screen->setStatsVisible(true);
    screen->setCursorsVisible(true);
    const auto from = screen->toView(0, 0.0025, 0.0);
    const auto to = screen->toView(0, 0.0065, 0.0);
    ASSERT_TRUE(from.has_value());
    ASSERT_TRUE(to.has_value());

    QMouseEvent press(QEvent::MouseButtonPress, *from, screen->mapToGlobal(*from), Qt::LeftButton, Qt::LeftButton,
                      Qt::NoModifier);
    QMouseEvent move(QEvent::MouseMove, *to, screen->mapToGlobal(*to), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, *to, screen->mapToGlobal(*to), Qt::LeftButton, Qt::NoButton,
                        Qt::NoModifier);
    QCoreApplication::sendEvent(screen.get(), &press);
    QCoreApplication::sendEvent(screen.get(), &move);
    QCoreApplication::sendEvent(screen.get(), &release);

    EXPECT_TRUE(screen->statsVisible());
    EXPECT_FALSE(screen->statsOverlayRect().isEmpty());
    const auto text = screen->cursorReadoutText().toStdString();
    EXPECT_THAT(text, HasSubstr("1 ms"));
    EXPECT_THAT(text, HasSubstr("1 kHz"));
}

TEST_F(OscilloscopeScreenTests, StatsOverlayThrottlesRapidUpdatesAndFlushesOnSettingsChange)
{
    screen->setStatsThrottleMilliseconds(60000);
    view.channels[0].metrics = {.rms = 0.707, .mean = 0.0, .minimum = -1.0, .maximum = 1.0, .peakToPeak = 2.0};
    screen->setView(view);

    view.channels[0].metrics = {.rms = 1.414, .mean = 0.0, .minimum = -2.0, .maximum = 2.0, .peakToPeak = 4.0};
    screen->setView(view);
    const auto whileThrottled = screen->statsOverlayText(0).toStdString();
    screen->setSettings(settings);
    const auto afterFlush = screen->statsOverlayText(0).toStdString();

    EXPECT_THAT(whileThrottled, HasSubstr("2 V"));
    EXPECT_THAT(afterFlush, HasSubstr("4 V"));
}

TEST_F(OscilloscopeScreenTests, DisplayHeldStateRendersDistinctHoldBadge)
{
    const auto liveImage = renderScreen(*screen);

    screen->setDisplayHeld(true);
    const auto heldImage = renderScreen(*screen);

    EXPECT_TRUE(screen->displayHeld());
    EXPECT_NE(liveImage, heldImage);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotDefaultsToLinearAndFormatsDecibels)
{
    SpectrumPlot plot;

    const auto initialScale = plot.scale();
    plot.setScale(SpectrumPlot::Scale::Decibels);

    EXPECT_EQ(initialScale, SpectrumPlot::Scale::Linear);
    EXPECT_EQ(plot.scale(), SpectrumPlot::Scale::Decibels);
    EXPECT_THAT(plot.formatMagnitude(1.0, "V").toStdString(), HasSubstr("0.0 dB"));
    EXPECT_THAT(plot.formatMagnitude(0.1, "V").toStdString(), HasSubstr("-20.0 dB"));
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotDecibelScaleSpacesDecadesEqually)
{
    SpectrumPlot plot;
    plot.resize(520, 220);
    zener::session::ChannelSpectra spectra{};
    spectra[0] = zener::calc::Spectrum{.points = 4096,
                                       .resolution = 10.0,
                                       .amplitudes = {0.0, 1.0, 0.1, 0.01}};
    plot.setSpectra(spectra, 40960.0);
    plot.setScale(SpectrumPlot::Scale::Decibels);

    const auto zeroDb = plot.toView(1000.0, 1.0);
    const auto minus20Db = plot.toView(1000.0, 0.1);
    const auto minus40Db = plot.toView(1000.0, 0.01);

    EXPECT_GT(minus20Db.y(), zeroDb.y());
    EXPECT_NEAR(minus20Db.y() - zeroDb.y(), minus40Db.y() - minus20Db.y(), 0.5);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotDecibelModeClampsZeroAmplitudeToFloor)
{
    SpectrumPlot plot;
    plot.resize(520, 220);
    zener::session::ChannelSpectra spectra{};
    spectra[0] = zener::calc::Spectrum{.points = 4096, .resolution = 10.0, .amplitudes = {0.0, 1.0}};
    plot.setSpectra(spectra, 40960.0);
    plot.setScale(SpectrumPlot::Scale::Decibels);

    const auto floorPoint = plot.toView(1000.0, 0.0);

    EXPECT_TRUE(std::isfinite(floorPoint.y()));
    EXPECT_NEAR(floorPoint.y(), plot.plotArea().bottom(), 0.5);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotTwoSidedMapsNegativeToPositiveFrequenciesAndDrawsBothPeaks)
{
    SpectrumPlot plot;
    plot.resize(520, 220);
    std::vector<double> bins(2501, 0.0);
    bins[100] = 1.0;
    zener::session::ChannelSpectra spectra{};
    spectra[0] = zener::calc::Spectrum{.points = 5000, .resolution = 10.0, .amplitudes = std::move(bins)};
    plot.setSpectra(spectra, 50000.0);

    plot.setSides(zener::calc::Sides::Two);
    const auto image = renderPlot(plot);

    const auto area = plot.plotArea();
    const auto background = image.pixelColor(QPoint(static_cast<int>(area.left() + 8), static_cast<int>(area.top() + 8)));
    EXPECT_NEAR(plot.toView(-25000.0, 0.0).x(), area.left(), 1.0);
    EXPECT_NEAR(plot.toView(0.0, 0.0).x(), area.center().x(), 1.0);
    EXPECT_NEAR(plot.toView(25000.0, 0.0).x(), area.right(), 1.0);
    EXPECT_NE(image.pixelColor(plot.toView(-1000.0, 0.5).toPoint()), background);
    EXPECT_NE(image.pixelColor(plot.toView(1000.0, 0.5).toPoint()), background);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotNamesNyquistLimitForSampleRate)
{
    SpectrumPlot plot;

    plot.setSpectra({}, 50000.0);

    const auto text = plot.nyquistText().toStdString();
    EXPECT_THAT(text, HasSubstr("Nyquist"));
    EXPECT_THAT(text, HasSubstr("25 kHz"));
}

struct SpectrumReferenceCase {
    SpectrumPlot::Scale scale;
    zener::calc::Magnitude magnitude;
    double value;
    const char* expectedVoltage;
    const char* expectedCurrent;
    const char* voltageAxisUnit;
    const char* currentAxisUnit;
};

class SpectrumReferenceTests : public OscilloscopeScreenTests,
                               public ::testing::WithParamInterface<SpectrumReferenceCase> {};

TEST_P(SpectrumReferenceTests, FormatsMagnitudeAndMixedAxisUnitsForMode)
{
    SpectrumPlot plot;
    plot.setChannelUnits({"V", "A"});

    plot.setScale(GetParam().scale);
    plot.setMagnitude(GetParam().magnitude);

    EXPECT_EQ(plot.formatMagnitude(GetParam().value, "V").toStdString(), GetParam().expectedVoltage);
    EXPECT_EQ(plot.formatMagnitude(GetParam().value, "A").toStdString(), GetParam().expectedCurrent);
    const auto axis = plot.verticalAxisUnit().toStdString();
    EXPECT_THAT(axis, HasSubstr(GetParam().voltageAxisUnit));
    EXPECT_THAT(axis, HasSubstr(GetParam().currentAxisUnit));
}

INSTANTIATE_TEST_SUITE_P(
    ScaleAndMagnitude, SpectrumReferenceTests,
    ::testing::Values(
        SpectrumReferenceCase{SpectrumPlot::Scale::Decibels, zener::calc::Magnitude::Amplitude, 1.0, "0.0 dBVp",
                              "0.0 dBAp", "dBVp", "dBAp"},
        SpectrumReferenceCase{SpectrumPlot::Scale::Linear, zener::calc::Magnitude::Power, 0.5, "0.5 V²", "0.5 A²", "V²",
                              "A²"},
        SpectrumReferenceCase{SpectrumPlot::Scale::Decibels, zener::calc::Magnitude::Power, 0.5, "-3.0 dBV", "-3.0 dBA",
                              "dBV", "dBA"}));

TEST_F(OscilloscopeScreenTests, SpectrumPlotMarksInvalidRegionBeyondValidRangeOneSided)
{
    SpectrumPlot plot;
    plot.resize(520, 220);
    plot.setSpectra({}, 50000.0);
    plot.setLimits({.step = 5e-6, .oversampling = 4.0, .halfRate = 25000.0, .validUpTo = 20000.0, .protectedUpTo = 180000.0});

    const auto image = renderPlot(plot);

    const auto sampleY = static_cast<int>(plot.plotArea().top() + plot.plotArea().height() * 0.37);
    const auto validColor = image.pixelColor(QPoint(static_cast<int>(plot.toView(10000.0, 0.0).x()), sampleY));
    const auto invalidColor = image.pixelColor(QPoint(static_cast<int>(plot.toView(22500.0, 0.0).x()), sampleY));
    EXPECT_NE(validColor, invalidColor);
}

TEST_F(OscilloscopeScreenTests, SpectrumPlotMarksInvalidRegionBeyondValidRangeTwoSided)
{
    SpectrumPlot plot;
    plot.resize(520, 220);
    plot.setSpectra({}, 50000.0);
    plot.setLimits({.step = 5e-6, .oversampling = 4.0, .halfRate = 25000.0, .validUpTo = 20000.0, .protectedUpTo = 180000.0});

    plot.setSides(zener::calc::Sides::Two);
    const auto image = renderPlot(plot);

    const auto sampleY = static_cast<int>(plot.plotArea().top() + plot.plotArea().height() * 0.37);
    const auto validColor = image.pixelColor(QPoint(static_cast<int>(plot.toView(10000.0, 0.0).x()), sampleY));
    const auto invalidPos = image.pixelColor(QPoint(static_cast<int>(plot.toView(22500.0, 0.0).x()), sampleY));
    const auto invalidNeg = image.pixelColor(QPoint(static_cast<int>(plot.toView(-22500.0, 0.0).x()), sampleY));
    EXPECT_NE(validColor, invalidPos);
    EXPECT_NE(validColor, invalidNeg);
}

}
