#include "FakeSession.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/instruments/SpectrumLimits.hpp>
#include <zener/ui/OscilloscopePanel.hpp>
#include <zener/ui/OscilloscopeScreen.hpp>
#include <zener/ui/RotaryKnob.hpp>
#include <zener/ui/SpectrumPlot.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QObject>
#include <QTabWidget>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using zener::calc::Spectrum;
using zener::contracts::ConfigureOscilloscope;
using zener::contracts::OscilloscopeSettings;
using zener::instruments::Column;
using zener::instruments::defaultOscilloscope;
using zener::instruments::OscilloscopeView;
using zener::session::ChannelSpectra;
using zener::ui::OscilloscopePanel;
using zener::ui::OscilloscopeScreen;
using zener::ui::RotaryKnob;
using zener::ui::SpectrumPlot;
using zener::ui::samples::FakeSession;

class PaintCounter : public QObject {
public:
    bool eventFilter(QObject*, QEvent* event) override
    {
        paints += event->type() == QEvent::Paint ? 1 : 0;
        return false;
    }

    int paints{0};
};

class OscilloscopePanelTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "oscilloscope";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        settings = defaultOscilloscope();
        view = {.start = 0.0, .end = 0.01, .triggerTime = 0.005, .sampleRate = 50e3};
        ON_CALL(session, oscilloscopeSettings("XSC1")).WillByDefault([this](const std::string&) { return settings; });
        ON_CALL(session, oscilloscopeView("XSC1", _)).WillByDefault([this](const std::string&, std::size_t) {
            return view;
        });
        ON_CALL(session, oscilloscopeSpectra("XSC1")).WillByDefault([this](const std::string&) { return spectra; });
        ON_CALL(session, execute(_)).WillByDefault([this](const zener::contracts::Command& command) {
            session.executed.push_back(command);
            if (session.nextResult.ok()) {
                if (const auto* configured = std::get_if<ConfigureOscilloscope>(&command)) {
                    settings = configured->settings;
                }
            }
            return session.nextResult;
        });
        panel = std::make_unique<OscilloscopePanel>(session, "XSC1");
        panel->resize(1040, 620);
        if (auto* screen = panel->findChild<OscilloscopeScreen*>()) {
            screen->setStatsThrottleMilliseconds(0);
        }
    }

    void dragOnScreen(QPointF from, QPointF to)
    {
        auto* screen = panel->findChild<OscilloscopeScreen*>();
        ASSERT_NE(screen, nullptr);
        QMouseEvent press(QEvent::MouseButtonPress, from, screen->mapToGlobal(from), Qt::LeftButton, Qt::LeftButton,
                          Qt::NoModifier);
        QMouseEvent move(QEvent::MouseMove, to, screen->mapToGlobal(to), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, to, screen->mapToGlobal(to), Qt::LeftButton, Qt::NoButton,
                            Qt::NoModifier);
        QCoreApplication::sendEvent(screen, &press);
        QCoreApplication::sendEvent(screen, &move);
        QCoreApplication::sendEvent(screen, &release);
    }

    template <typename Widget>
    Widget* control(const char* name) const
    {
        return panel->findChild<Widget*>(name);
    }

    QString labelText(const char* name) const
    {
        const auto* label = control<QLabel>(name);
        return label == nullptr ? QString() : label->text();
    }

    QStringList comboItems(const char* name) const
    {
        QStringList items;
        const auto* box = control<QComboBox>(name);
        if (box == nullptr) {
            return items;
        }
        for (int index = 0; index < box->count(); ++index) {
            items.append(box->itemText(index));
        }
        return items;
    }

    void enterText(const char* name, const QString& text)
    {
        auto* field = control<QLineEdit>(name);
        ASSERT_NE(field, nullptr) << name;
        field->setText(text);
        emit field->editingFinished();
    }

    void editKnob(const char* name, const QString& text)
    {
        auto* knob = control<RotaryKnob>(name);
        ASSERT_NE(knob, nullptr) << name;
        const auto pos = knob->valueRect().center();
        QMouseEvent press(QEvent::MouseButtonPress, pos, knob->mapToGlobal(pos), Qt::LeftButton, Qt::LeftButton,
                          Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, pos, knob->mapToGlobal(pos), Qt::LeftButton, Qt::NoButton,
                            Qt::NoModifier);
        QCoreApplication::sendEvent(knob, &press);
        QCoreApplication::sendEvent(knob, &release);
        auto* editor = knob->findChild<QLineEdit*>();
        ASSERT_NE(editor, nullptr) << name;
        editor->setText(text);
        QKeyEvent confirm(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QCoreApplication::sendEvent(editor, &confirm);
    }

    void dragKnob(const char* name, double deltaY)
    {
        auto* knob = control<RotaryKnob>(name);
        ASSERT_NE(knob, nullptr) << name;
        const auto start = knob->dialRect().center();
        const auto mid = start + QPointF(0.0, deltaY * 0.5);
        const auto end = start + QPointF(0.0, deltaY);
        QMouseEvent press(QEvent::MouseButtonPress, start, knob->mapToGlobal(start), Qt::LeftButton, Qt::LeftButton,
                          Qt::NoModifier);
        QMouseEvent move1(QEvent::MouseMove, mid, knob->mapToGlobal(mid), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent move2(QEvent::MouseMove, end, knob->mapToGlobal(end), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, end, knob->mapToGlobal(end), Qt::LeftButton, Qt::NoButton,
                            Qt::NoModifier);
        QCoreApplication::sendEvent(knob, &press);
        QCoreApplication::sendEvent(knob, &move1);
        QCoreApplication::sendEvent(knob, &move2);
        QCoreApplication::sendEvent(knob, &release);
    }

    void loadToneSpectrum(std::size_t channel, double amplitude)
    {
        settings.spectrum.enabled = true;
        spectra[channel] = Spectrum{.points = 65536,
                                    .resolution = 50000.0 / 65536.0,
                                    .amplitudes = std::vector<double>(32769, 0.0),
                                    .highestPeak = zener::calc::Peak{.frequency = 1000.0, .amplitude = amplitude}};
        panel->refreshSettings();
        panel->refreshSpectra();
    }

    void selectOversampling(int factorValue)
    {
        auto* factor = control<QComboBox>("spectrum_oversampling");
        ASSERT_NE(factor, nullptr);
        const auto index = factor->findData(factorValue);
        ASSERT_GE(index, 0);
        factor->setCurrentIndex(index);
        emit factor->activated(index);
    }

    NiceMock<FakeSession> session;
    OscilloscopeSettings settings;
    OscilloscopeView view;
    ChannelSpectra spectra{};
    std::unique_ptr<OscilloscopePanel> panel;
};

struct DivisionCase {
    double voltsPerDivision;
    double expectedDivisions;
};

class OscilloscopeDivisionTests : public OscilloscopePanelTests,
                                  public ::testing::WithParamInterface<DivisionCase> {};

TEST_P(OscilloscopeDivisionTests, ScreenMapsFourVoltsPeakToPeakToExpectedDivisions)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    ASSERT_NE(screen, nullptr);
    settings.channel_1.volts_per_division = GetParam().voltsPerDivision;
    screen->setSettings(settings);
    screen->setView(view);

    const auto divisionHeight = screen->plotArea().height() / static_cast<double>(settings.vertical_divisions);
    const auto high = screen->toView(0, 0.005, 2.0);
    const auto low = screen->toView(0, 0.005, -2.0);

    ASSERT_TRUE(high.has_value());
    ASSERT_TRUE(low.has_value());
    EXPECT_NEAR((low->y() - high->y()) / divisionHeight, GetParam().expectedDivisions, 0.05);
}

INSTANTIATE_TEST_SUITE_P(VoltsPerDivision, OscilloscopeDivisionTests,
                         ::testing::Values(DivisionCase{1.0, 4.0}, DivisionCase{2.0, 2.0}));

TEST_F(OscilloscopePanelTests, SourceListOffersWiredPinAndSameSignalsAsSelector)
{
    const auto items = comboItems("ch1_source");

    EXPECT_EQ(items, (QStringList{"Wired pin", "V(V1.positive, S1.1)", "V(S1.2, R1.1)", "V(R1.2, D1.anode)", "I(D1)",
                                  "I(R1)", "I(S1)", "I(V1)"}));
}

TEST_F(OscilloscopePanelTests, HigherRequestedRateShowsBothRatesAndWarning)
{
    settings.sample_rate = 200e3;
    view.sampleRate = 50e3;

    panel->refreshSettings();
    panel->refresh();

    const auto notice = labelText("rate_notice_label").toStdString();
    EXPECT_THAT(notice, HasSubstr("200"));
    EXPECT_THAT(notice, HasSubstr("50"));
    EXPECT_THAT(notice, HasSubstr("new run"));
    EXPECT_THAT(notice, HasSubstr("slow"));
}

TEST_F(OscilloscopePanelTests, IncompleteViewAndMissingTriggerAreShown)
{
    view.isIncomplete = true;
    view.triggerTime.reset();

    panel->refresh();

    const auto notice = labelText("notice_label").toLower().toStdString();
    EXPECT_THAT(notice, HasSubstr("incomplete"));
    EXPECT_THAT(notice, HasSubstr("no trigger"));
}

TEST_F(OscilloscopePanelTests, RejectedSettingShowsErrorAndPreviousValue)
{
    session.nextResult = {.code = "invalid_setting",
                          .message = "'sample_rate' must be from 1000 to 1000000 samples per second"};

    enterText("sample_rate", "500");

    EXPECT_THAT(labelText("error_label").toStdString(), HasSubstr("sample_rate"));
    const auto* field = control<QLineEdit>("sample_rate");
    ASSERT_NE(field, nullptr);
    EXPECT_DOUBLE_EQ(field->text().toDouble(), 50000.0);
}

TEST_F(OscilloscopePanelTests, EditingKnobEmitsConfigureOscilloscopeWithAllSettings)
{
    editKnob("ch2_volts_per_division", "2.5");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    const auto& command = std::get<ConfigureOscilloscope>(session.executed.front());
    EXPECT_EQ(command.component_id, "XSC1");
    EXPECT_DOUBLE_EQ(command.settings.channel_2.volts_per_division, 2.5);
    EXPECT_DOUBLE_EQ(command.settings.sample_rate, 50000.0);
}

TEST_F(OscilloscopePanelTests, ChannelSettingKnobsAndControlsExist)
{
    EXPECT_NE(control<RotaryKnob>("ch1_volts_per_division"), nullptr);
    EXPECT_NE(control<RotaryKnob>("ch1_position"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch1_bandwidth"), nullptr);
    EXPECT_NE(control<QComboBox>("ch1_source"), nullptr);
    EXPECT_NE(control<RotaryKnob>("ch2_volts_per_division"), nullptr);
    EXPECT_NE(control<RotaryKnob>("ch2_position"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch2_bandwidth"), nullptr);
    EXPECT_NE(control<QComboBox>("ch2_source"), nullptr);
}

TEST_F(OscilloscopePanelTests, TriggerTimebaseHoldStatsSpectrumAndCursorControlsExist)
{
    EXPECT_NE(control<QComboBox>("trigger_channel"), nullptr);
    EXPECT_NE(control<QComboBox>("trigger_slope"), nullptr);
    EXPECT_NE(control<RotaryKnob>("trigger_level"), nullptr);
    EXPECT_NE(control<QComboBox>("trigger_mode"), nullptr);
    EXPECT_NE(control<RotaryKnob>("seconds_per_division"), nullptr);
    EXPECT_NE(control<RotaryKnob>("delay"), nullptr);
    EXPECT_NE(control<QLineEdit>("vertical_divisions"), nullptr);
    EXPECT_NE(control<QLineEdit>("sample_rate"), nullptr);
    EXPECT_NE(control<QAbstractButton>("display_hold"), nullptr);
    EXPECT_NE(control<QAbstractButton>("stats_enabled"), nullptr);
    EXPECT_NE(control<QAbstractButton>("spectrum_enabled"), nullptr);
    EXPECT_NE(control<QComboBox>("spectrum_points"), nullptr);
    EXPECT_NE(control<QAbstractButton>("cursors_enabled"), nullptr);
}

TEST_F(OscilloscopePanelTests, MetricsAreShownInScreenOverlayForEachChannel)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    ASSERT_NE(screen, nullptr);
    view.channels[0].columns = {Column{.lowest = -1.0, .highest = 1.0}};
    view.channels[0].metrics = {.rms = 0.707,
                                .alternatingRms = 0.707,
                                .mean = 0.0,
                                .minimum = -1.25,
                                .maximum = 2.75,
                                .peakToPeak = 4.0,
                                .frequency = 1000.0,
                                .period = 0.001};

    panel->refresh();

    const auto metrics = screen->statsOverlayText(0).toStdString();
    EXPECT_THAT(metrics, HasSubstr("1 kHz"));
    EXPECT_THAT(metrics, HasSubstr("4 V"));
    EXPECT_THAT(metrics, HasSubstr("Min -1.25 V"));
    EXPECT_THAT(metrics, HasSubstr("Max 2.75 V"));
}

TEST_F(OscilloscopePanelTests, StatsToggleHidesAndShowsOverlayWithoutEmittingCommand)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    auto* toggle = control<QAbstractButton>("stats_enabled");
    ASSERT_NE(screen, nullptr);
    ASSERT_NE(toggle, nullptr);

    toggle->setChecked(false);
    const bool hiddenAfterOff = !screen->statsVisible();
    toggle->setChecked(true);

    EXPECT_TRUE(hiddenAfterOff);
    EXPECT_TRUE(screen->statsVisible());
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, HoldFreezesDisplayedTraceAndMetricsWithoutCommand)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    auto* hold = control<QAbstractButton>("display_hold");
    ASSERT_NE(screen, nullptr);
    ASSERT_NE(hold, nullptr);
    view.channels[0].metrics = {.rms = 0.707, .mean = 0.0, .minimum = -1.0, .maximum = 1.0, .peakToPeak = 2.0};
    panel->refresh();

    hold->setChecked(true);
    view.channels[0].metrics = {.rms = 2.121, .mean = 0.0, .minimum = -3.0, .maximum = 3.0, .peakToPeak = 6.0};
    panel->refresh();

    EXPECT_TRUE(screen->displayHeld());
    EXPECT_THAT(screen->statsOverlayText(0).toStdString(), HasSubstr("2 V"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, HoldKeepsCursorsAndVerticalScalingInteractiveOnFrozenTrace)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    auto* hold = control<QAbstractButton>("display_hold");
    auto* cursors = control<QAbstractButton>("cursors_enabled");
    ASSERT_NE(screen, nullptr);
    ASSERT_NE(hold, nullptr);
    ASSERT_NE(cursors, nullptr);
    view.channels[0].metrics = {.rms = 0.707, .mean = 0.0, .minimum = -1.0, .maximum = 1.0, .peakToPeak = 2.0};
    panel->refresh();
    hold->setChecked(true);
    cursors->setChecked(true);
    const auto beforeHigh = screen->toView(0, 0.005, 1.0);
    const auto initialFirst = screen->toView(0, 0.0025, 0.0);
    const auto targetFirst = screen->toView(0, 0.0065, 0.0);
    ASSERT_TRUE(beforeHigh && initialFirst && targetFirst);

    dragOnScreen(*initialFirst, *targetFirst);
    editKnob("ch1_volts_per_division", "2");
    view.channels[0].metrics = {.rms = 2.121, .mean = 0.0, .minimum = -3.0, .maximum = 3.0, .peakToPeak = 6.0};
    panel->refresh();
    const auto afterHigh = screen->toView(0, 0.005, 1.0);

    ASSERT_TRUE(afterHigh.has_value());
    EXPECT_GT(afterHigh->y(), beforeHigh->y());
    EXPECT_THAT(labelText("cursor_label").toStdString(), HasSubstr("1 ms"));
    EXPECT_THAT(screen->statsOverlayText(0).toStdString(), HasSubstr("2 V"));
}

TEST_F(OscilloscopePanelTests, ReleasingHoldResumesLiveUpdatesImmediately)
{
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    auto* hold = control<QAbstractButton>("display_hold");
    ASSERT_NE(screen, nullptr);
    ASSERT_NE(hold, nullptr);
    view.channels[0].metrics = {.rms = 0.707, .mean = 0.0, .minimum = -1.0, .maximum = 1.0, .peakToPeak = 2.0};
    panel->refresh();
    hold->setChecked(true);
    view.channels[0].metrics = {.rms = 2.121, .mean = 0.0, .minimum = -3.0, .maximum = 3.0, .peakToPeak = 6.0};
    panel->refresh();

    hold->setChecked(false);

    EXPECT_FALSE(screen->displayHeld());
    EXPECT_THAT(screen->statsOverlayText(0).toStdString(), HasSubstr("6 V"));
}

TEST_F(OscilloscopePanelTests, DraggingKnobCoalescesLiveUpdatesIntoSingleCommit)
{
    dragKnob("ch1_position", -36.0);

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    const auto& command = std::get<ConfigureOscilloscope>(session.executed.front());
    EXPECT_GT(command.settings.channel_1.position, 0.0);
}

TEST_F(OscilloscopePanelTests, RefreshDoesNotQuerySpectraOnEveryFrame)
{
    EXPECT_CALL(session, oscilloscopeSpectra("XSC1")).Times(0);

    panel->refresh();
}

TEST_F(OscilloscopePanelTests, DraggingTimeCursorsOneMillisecondApartShowsOneMsAndOneKhzWithoutCommand)
{
    auto* cursors = control<QAbstractButton>("cursors_enabled");
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    ASSERT_NE(cursors, nullptr);
    ASSERT_NE(screen, nullptr);
    cursors->setChecked(true);
    const auto initialFirst = screen->toView(0, 0.0025, 0.0);
    const auto targetFirst = screen->toView(0, 0.0065, 0.0);
    ASSERT_TRUE(initialFirst.has_value());
    ASSERT_TRUE(targetFirst.has_value());

    dragOnScreen(*initialFirst, *targetFirst);

    const auto text = labelText("cursor_label").toStdString();
    EXPECT_THAT(text, HasSubstr("1 ms"));
    EXPECT_THAT(text, HasSubstr("1 kHz"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, TimeCursorsStayOnTheScreenDuringARun)
{
    auto* cursors = control<QAbstractButton>("cursors_enabled");
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    ASSERT_NE(cursors, nullptr);
    ASSERT_NE(screen, nullptr);
    cursors->setChecked(true);
    const auto shownAtFirst = screen->toView(0, 0.0025, 0.0);
    const auto target = screen->toView(0, 0.0065, 0.0);
    ASSERT_TRUE(shownAtFirst && target);

    view.start = 1.0;
    view.end = 1.01;
    view.triggerTime = 1.005;
    panel->refresh();
    dragOnScreen(*shownAtFirst, *target);

    EXPECT_THAT(labelText("cursor_label").toStdString(), HasSubstr("1 ms"));
}

TEST_F(OscilloscopePanelTests, RateThatDiffersOnlyByRoundingShowsNoWarning)
{
    view.sampleRate = 1.0 / 20e-6 * (1.0 - 1e-12);

    panel->refresh();

    EXPECT_EQ(labelText("rate_notice_label"), "");
}

TEST_F(OscilloscopePanelTests, InvalidTextKeepsItsErrorAfterARefresh)
{
    enterText("sample_rate", "abc");

    panel->refresh();

    EXPECT_NE(labelText("error_label"), "");
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, InvalidKnobInlineInputShowsErrorAndKeepsPreviousValue)
{
    editKnob("ch1_volts_per_division", "abc");

    panel->refresh();

    EXPECT_NE(labelText("error_label"), "");
    EXPECT_TRUE(session.executed.empty());
    const auto* knob = control<RotaryKnob>("ch1_volts_per_division");
    ASSERT_NE(knob, nullptr);
    EXPECT_DOUBLE_EQ(knob->value(), 1.0);
}

TEST_F(OscilloscopePanelTests, SourceOnAnotherPinOfItsNetIsKeptByOtherChanges)
{
    settings.channel_1.source = zener::contracts::ChannelSource{.component_id = "R1", .pin = "1"};
    panel->refreshSources();
    panel->refreshSettings();

    editKnob("ch1_volts_per_division", "2");

    EXPECT_EQ(control<QComboBox>("ch1_source")->currentText(), "V(S1.2, R1.1)");
    EXPECT_TRUE(settings.channel_1.source.has_value());
}

TEST_F(OscilloscopePanelTests, SpectrumDisplaysPeakFrequencyAndAmplitude)
{
    settings.spectrum.enabled = true;
    spectra[0] = Spectrum{.points = 65536,
                          .resolution = 50000.0 / 65536.0,
                          .amplitudes = std::vector<double>(32769, 0.0),
                          .highestPeak = zener::calc::Peak{.frequency = 1000.0, .amplitude = 1.0}};

    panel->refreshSettings();
    panel->refreshSpectra();

    const auto peak = labelText("ch1_peak_label").toStdString();
    EXPECT_THAT(peak, HasSubstr("1 V"));
    EXPECT_THAT(peak, HasSubstr("1 kHz"));
}

TEST_F(OscilloscopePanelTests, SpectrumShowsResolutionDurationAndPointsInUse)
{
    settings.spectrum.enabled = true;
    settings.spectrum.points = 262144;
    settings.sample_rate = 50000.0;
    view.sampleRate = 50000.0;
    spectra[0] = Spectrum{.points = 65536,
                          .resolution = 50000.0 / 65536.0,
                          .amplitudes = std::vector<double>(32769, 0.0)};

    panel->refreshSettings();
    panel->refresh();
    panel->refreshSpectra();

    const auto info = labelText("spectrum_info_label").toStdString();
    EXPECT_THAT(info, HasSubstr("0.19 Hz"));
    EXPECT_THAT(info, HasSubstr("5.2 s"));
    EXPECT_THAT(info, HasSubstr("65536"));
}

TEST_F(OscilloscopePanelTests, DisplayUsesDedicatedOscilloscopeAndFftTabs)
{
    auto* tabs = control<QTabWidget>("display_tabs");
    auto* screen = panel->findChild<OscilloscopeScreen*>();
    auto* spectrum = panel->findChild<SpectrumPlot*>();

    ASSERT_NE(tabs, nullptr);
    ASSERT_NE(screen, nullptr);
    ASSERT_NE(spectrum, nullptr);
    EXPECT_EQ(tabs->count(), 2);
    EXPECT_TRUE(tabs->widget(0)->isAncestorOf(screen));
    EXPECT_TRUE(tabs->widget(1)->isAncestorOf(spectrum));
}

TEST_F(OscilloscopePanelTests, SwitchingToFftTabEnablesSpectrumAcquisition)
{
    auto* tabs = control<QTabWidget>("display_tabs");
    ASSERT_NE(tabs, nullptr);
    ASSERT_FALSE(settings.spectrum.enabled);

    tabs->setCurrentIndex(1);

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    EXPECT_TRUE(std::get<ConfigureOscilloscope>(session.executed.front()).settings.spectrum.enabled);
}

TEST_F(OscilloscopePanelTests, SpectrumScaleToggleSwitchesPlotAndPeakToDecibelsWithoutCommand)
{
    settings.spectrum.enabled = true;
    spectra[0] = Spectrum{.points = 65536,
                          .resolution = 50000.0 / 65536.0,
                          .amplitudes = std::vector<double>(32769, 0.0),
                          .highestPeak = zener::calc::Peak{.frequency = 1000.0, .amplitude = 0.1}};
    panel->refreshSettings();
    panel->refreshSpectra();
    auto* dbToggle = control<QAbstractButton>("spectrum_db_scale");
    auto* spectrum = panel->findChild<SpectrumPlot*>();
    ASSERT_NE(dbToggle, nullptr);
    ASSERT_NE(spectrum, nullptr);

    dbToggle->setChecked(true);

    EXPECT_EQ(spectrum->scale(), SpectrumPlot::Scale::Decibels);
    EXPECT_THAT(labelText("ch1_peak_label").toStdString(), HasSubstr("-20.0 dB"));
    EXPECT_THAT(labelText("ch1_peak_label").toStdString(), HasSubstr("1 kHz"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, FftSidesToggleSwitchesBetweenTwoSidedAndOneSidedWithoutCommand)
{
    loadToneSpectrum(0, 1.0);
    auto* sides = control<QAbstractButton>("spectrum_sides");
    auto* spectrum = panel->findChild<SpectrumPlot*>();
    ASSERT_NE(sides, nullptr);
    ASSERT_NE(spectrum, nullptr);

    sides->setChecked(true);
    const auto twoSidedPeak = labelText("ch1_peak_label").toStdString();
    const auto twoSidedMode = spectrum->sides();
    sides->setChecked(false);
    const auto oneSidedPeak = labelText("ch1_peak_label").toStdString();

    EXPECT_EQ(twoSidedMode, zener::calc::Sides::Two);
    EXPECT_EQ(spectrum->sides(), zener::calc::Sides::One);
    EXPECT_THAT(twoSidedPeak, HasSubstr("500 mV"));
    EXPECT_THAT(oneSidedPeak, HasSubstr("1 V"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, FftSidesToggleUpdatesHeldSpectrumWithoutCommand)
{
    loadToneSpectrum(0, 1.0);
    auto* hold = control<QAbstractButton>("display_hold");
    auto* sides = control<QAbstractButton>("spectrum_sides");
    auto* spectrum = panel->findChild<SpectrumPlot*>();
    ASSERT_NE(hold, nullptr);
    ASSERT_NE(sides, nullptr);
    ASSERT_NE(spectrum, nullptr);
    hold->setChecked(true);

    sides->setChecked(true);

    EXPECT_EQ(spectrum->sides(), zener::calc::Sides::Two);
    EXPECT_THAT(labelText("ch1_peak_label").toStdString(), HasSubstr("500 mV"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, FftPowerToggleSwitchesLinearAndDecibelReadoutsWithoutCommand)
{
    loadToneSpectrum(0, 1.0);
    auto* power = control<QAbstractButton>("spectrum_magnitude");
    auto* dbToggle = control<QAbstractButton>("spectrum_db_scale");
    ASSERT_NE(power, nullptr);
    ASSERT_NE(dbToggle, nullptr);

    power->setChecked(true);
    const auto linearPower = labelText("ch1_peak_label").toStdString();
    dbToggle->setChecked(true);
    const auto decibelPower = labelText("ch1_peak_label").toStdString();

    EXPECT_THAT(linearPower, HasSubstr("0.5 V²"));
    EXPECT_THAT(linearPower, HasSubstr("1 kHz"));
    EXPECT_THAT(decibelPower, HasSubstr("-3.0 dBV"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, FftDecibelReadoutUsesChannelReferenceForVoltageAndCurrent)
{
    settings.channel_2.source = zener::contracts::ChannelSource{.component_id = "R1"};
    loadToneSpectrum(0, 1.0);
    loadToneSpectrum(1, 1.0);
    auto* dbToggle = control<QAbstractButton>("spectrum_db_scale");
    ASSERT_NE(dbToggle, nullptr);

    dbToggle->setChecked(true);

    EXPECT_THAT(labelText("ch1_peak_label").toStdString(), HasSubstr("0.0 dBVp"));
    EXPECT_THAT(labelText("ch2_peak_label").toStdString(), HasSubstr("0.0 dBAp"));
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, AntiAliasControlsEmitSettingsAndShowStepAndProtection)
{
    auto* antiAlias = control<QAbstractButton>("spectrum_anti_alias");
    ASSERT_NE(antiAlias, nullptr);

    antiAlias->setChecked(true);
    session.view.state = zener::contracts::SimulationState::Running;
    view.spectrumLimits = zener::instruments::limitsOf(settings, 5e-6);
    panel->refresh();

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    const auto& applied = std::get<ConfigureOscilloscope>(session.executed.front()).settings.spectrum;
    EXPECT_TRUE(applied.anti_alias);
    EXPECT_EQ(applied.oversampling, 4);
    const auto limits = labelText("spectrum_limits_label").toStdString();
    EXPECT_THAT(limits, HasSubstr("5 µs"));
    EXPECT_THAT(limits, HasSubstr("180 kHz"));
    EXPECT_THAT(limits, HasSubstr("25 kHz"));
    EXPECT_EQ(labelText("spectrum_warning_label"), "");
}

TEST_F(OscilloscopePanelTests, ChangingFactorDuringRunShowsActiveFactorPendingWarningAndAttenuation)
{
    settings.spectrum.anti_alias = true;
    settings.spectrum.oversampling = 1;
    session.view.state = zener::contracts::SimulationState::Running;
    view.spectrumLimits = zener::instruments::limitsOf(settings, 20e-6);
    panel->refreshSettings();
    panel->refresh();

    selectOversampling(4);

    ASSERT_EQ(session.executed.size(), 1U);
    EXPECT_EQ(std::get<ConfigureOscilloscope>(session.executed.front()).settings.spectrum.oversampling, 4);
    const auto warning = labelText("spectrum_warning_label").toStdString();
    EXPECT_THAT(warning, HasSubstr("1"));
    EXPECT_THAT(warning, HasSubstr("4"));
    EXPECT_THAT(warning, HasSubstr("new run"));
    EXPECT_THAT(warning, HasSubstr("slow"));
    EXPECT_THAT(warning, HasSubstr("false tones"));
    EXPECT_THAT(warning, HasSubstr("28"));
}

TEST_F(OscilloscopePanelTests, AliasingWarningAppearsWhenFilterIsOff)
{
    session.view.state = zener::contracts::SimulationState::Stopped;
    view.spectrumLimits = zener::instruments::limitsOf(settings, 20e-6);

    panel->refreshSettings();
    panel->refresh();

    EXPECT_THAT(labelText("spectrum_warning_label").toStdString(), HasSubstr("false tones"));
}

TEST_F(OscilloscopePanelTests, AntiAliasAtFactorTwoClearsWarningAndShowsNeededStepBeforeRun)
{
    session.view.state = zener::contracts::SimulationState::Stopped;
    view.spectrumLimits = zener::instruments::limitsOf(settings, 20e-6);
    auto* antiAlias = control<QAbstractButton>("spectrum_anti_alias");
    ASSERT_NE(antiAlias, nullptr);

    selectOversampling(2);
    antiAlias->setChecked(true);

    EXPECT_EQ(labelText("spectrum_warning_label"), "");
    const auto limits = labelText("spectrum_limits_label").toStdString();
    EXPECT_THAT(limits, HasSubstr("10 µs"));
    EXPECT_THAT(limits, HasSubstr("80 kHz"));
}

TEST_F(OscilloscopePanelTests, FrameWithTheSameLimitsDoesNotPaintTheSpectrumAgain)
{
    session.view.state = zener::contracts::SimulationState::Running;
    view.spectrumLimits = zener::instruments::limitsOf(settings, 20e-6);
    loadToneSpectrum(0, 1.0);
    control<QTabWidget>("display_tabs")->setCurrentIndex(1);
    panel->show();
    panel->refresh();
    QCoreApplication::processEvents();
    PaintCounter counter;
    panel->findChild<SpectrumPlot*>()->installEventFilter(&counter);

    panel->refresh();
    QCoreApplication::processEvents();

    EXPECT_EQ(counter.paints, 0);
}

TEST_F(OscilloscopePanelTests, HeldSpectrumKeepsItsAxisWhenTheRateChanges)
{
    loadToneSpectrum(0, 1.0);
    panel->refresh();
    auto* hold = control<QAbstractButton>("display_hold");
    auto* spectrum = panel->findChild<SpectrumPlot*>();
    ASSERT_NE(hold, nullptr);
    ASSERT_NE(spectrum, nullptr);
    hold->setChecked(true);
    const double before = spectrum->toView(1000.0, 0.0).x();

    settings.sample_rate = 200e3;
    panel->refreshSettings();

    EXPECT_NEAR(spectrum->toView(1000.0, 0.0).x(), before, 0.01);
}

}
