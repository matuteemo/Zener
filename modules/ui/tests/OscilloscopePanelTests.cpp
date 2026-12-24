#include "FakeSession.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/ui/OscilloscopePanel.hpp>
#include <zener/ui/OscilloscopeScreen.hpp>
#include <zener/ui/SpectrumPlot.hpp>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>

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
using zener::ui::SpectrumPlot;
using zener::ui::samples::FakeSession;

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
        panel->resize(900, 640);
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

TEST_F(OscilloscopePanelTests, ChangingSettingEmitsConfigureOscilloscopeWithAllSettings)
{
    enterText("ch2_volts_per_division", "2.5");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    const auto& command = std::get<ConfigureOscilloscope>(session.executed.front());
    EXPECT_EQ(command.component_id, "XSC1");
    EXPECT_DOUBLE_EQ(command.settings.channel_2.volts_per_division, 2.5);
    EXPECT_DOUBLE_EQ(command.settings.sample_rate, 50000.0);
}

TEST_F(OscilloscopePanelTests, ChannelSettingControlsAndMetricsExist)
{
    EXPECT_NE(control<QLineEdit>("ch1_volts_per_division"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch1_position"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch1_bandwidth"), nullptr);
    EXPECT_NE(control<QComboBox>("ch1_source"), nullptr);
    EXPECT_NE(control<QLabel>("ch1_metrics_label"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch2_volts_per_division"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch2_position"), nullptr);
    EXPECT_NE(control<QLineEdit>("ch2_bandwidth"), nullptr);
    EXPECT_NE(control<QComboBox>("ch2_source"), nullptr);
    EXPECT_NE(control<QLabel>("ch2_metrics_label"), nullptr);
}

TEST_F(OscilloscopePanelTests, TriggerTimebaseSpectrumAndCursorControlsExist)
{
    EXPECT_NE(control<QComboBox>("trigger_channel"), nullptr);
    EXPECT_NE(control<QComboBox>("trigger_slope"), nullptr);
    EXPECT_NE(control<QLineEdit>("trigger_level"), nullptr);
    EXPECT_NE(control<QComboBox>("trigger_mode"), nullptr);
    EXPECT_NE(control<QLineEdit>("seconds_per_division"), nullptr);
    EXPECT_NE(control<QLineEdit>("delay"), nullptr);
    EXPECT_NE(control<QLineEdit>("vertical_divisions"), nullptr);
    EXPECT_NE(control<QLineEdit>("sample_rate"), nullptr);
    EXPECT_NE(control<QCheckBox>("spectrum_enabled"), nullptr);
    EXPECT_NE(control<QComboBox>("spectrum_points"), nullptr);
    EXPECT_NE(control<QCheckBox>("cursors_enabled"), nullptr);
}

TEST_F(OscilloscopePanelTests, MetricsAreShownForEachChannel)
{
    view.channels[0].columns = {Column{.lowest = -1.0, .highest = 1.0}};
    view.channels[0].metrics = {.rms = 0.707,
                                .alternatingRms = 0.707,
                                .mean = 0.0,
                                .minimum = -1.0,
                                .maximum = 1.0,
                                .peakToPeak = 2.0,
                                .frequency = 1000.0,
                                .period = 0.001};

    panel->refresh();

    const auto metrics = labelText("ch1_metrics_label").toStdString();
    EXPECT_THAT(metrics, HasSubstr("1 kHz"));
    EXPECT_THAT(metrics, HasSubstr("2 V"));
}

TEST_F(OscilloscopePanelTests, DraggingTimeCursorsOneMillisecondApartShowsOneMsAndOneKhzWithoutCommand)
{
    auto* cursors = control<QCheckBox>("cursors_enabled");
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
    auto* cursors = control<QCheckBox>("cursors_enabled");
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

TEST_F(OscilloscopePanelTests, MetricsIncludeTheMinimumAndTheMaximum)
{
    view.channels[0].metrics = {.rms = 1.5, .minimum = -1.25, .maximum = 2.75, .peakToPeak = 4.0};

    panel->refresh();

    const auto metrics = labelText("ch1_metrics_label").toStdString();
    EXPECT_THAT(metrics, HasSubstr("Min -1.25 V"));
    EXPECT_THAT(metrics, HasSubstr("Max 2.75 V"));
}

TEST_F(OscilloscopePanelTests, InvalidTextKeepsItsErrorAfterARefresh)
{
    enterText("sample_rate", "abc");

    panel->refresh();

    EXPECT_NE(labelText("error_label"), "");
    EXPECT_TRUE(session.executed.empty());
}

TEST_F(OscilloscopePanelTests, SourceOnAnotherPinOfItsNetIsKeptByOtherChanges)
{
    settings.channel_1.source = zener::contracts::ChannelSource{.component_id = "R1", .pin = "1"};
    panel->refreshSources();
    panel->refreshSettings();

    enterText("ch1_volts_per_division", "2");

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

}
