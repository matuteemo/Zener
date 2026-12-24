#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/ui/MultimeterPanel.hpp>
#include <zener/ui/OscilloscopePanel.hpp>

#include <QLabel>
#include <QTimer>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using zener::contracts::MultimeterSettings;
using zener::contracts::OscilloscopeSettings;
using zener::contracts::SimulationState;
using zener::instruments::defaultMultimeter;
using zener::instruments::defaultOscilloscope;
using zener::instruments::MultimeterReading;
using zener::instruments::OscilloscopeView;
using zener::instruments::ReadingState;
using zener::session::ChannelSpectra;
using zener::session::Event;
using zener::ui::MultimeterPanel;
using zener::ui::OscilloscopePanel;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

const auto scopePosition = at(-6, 8);
const auto meterPosition = at(6, 8);

class InstrumentWindowTests : public MainWindowFixture {
protected:
    void SetUp() override
    {
        scopeSettings = defaultOscilloscope();
        meterSettings = defaultMultimeter();
        meterReading = {.state = ReadingState::Valid, .direct = 3.3, .total = 3.3, .sampleRate = 50e3};
        scopeView = {.start = 0.0, .end = 0.01, .triggerTime = 0.005, .sampleRate = 50e3};
        session.shownCircuit.components.push_back(
            {.id = "XSC1",
             .library_id = "oscilloscope",
             .reference = "XSC1",
             .position = scopePosition,
             .parameters = {{"input_resistance", 1e7}},
             .pins = {{.name = "channel_1", .position = at(-9, 7)},
                      {.name = "channel_2", .position = at(-9, 9)},
                      {.name = "reference", .position = at(-6, 11)}}});
        session.shownCircuit.components.push_back(
            {.id = "XMM1",
             .library_id = "multimeter",
             .reference = "XMM1",
             .position = meterPosition,
             .parameters = {{"input_resistance", 1e7}, {"shunt_resistance", 0.01}},
             .pins = {{.name = "ampere", .position = at(4, 11)},
                      {.name = "common", .position = at(6, 11)},
                      {.name = "volt_ohm", .position = at(8, 11)}}});
        session.shownNets.componentPins.push_back({10, 11, 1});
        session.shownNets.componentPins.push_back({12, 1, 13});
        ON_CALL(session, oscilloscopeSettings("XSC1")).WillByDefault([this](const std::string&) {
            return scopeSettings;
        });
        ON_CALL(session, oscilloscopeView("XSC1", _)).WillByDefault([this](const std::string&, std::size_t) {
            return scopeView;
        });
        ON_CALL(session, oscilloscopeSpectra("XSC1")).WillByDefault([this](const std::string&) {
            return scopeSpectra;
        });
        ON_CALL(session, multimeterSettings("XMM1")).WillByDefault([this](const std::string&) {
            return meterSettings;
        });
        ON_CALL(session, multimeterReading("XMM1")).WillByDefault([this](const std::string&) {
            return meterReading;
        });
        ASSERT_NO_FATAL_FAILURE(open(session));
    }

    void TearDown() override { window.reset(); }

    void doubleClick(zener::contracts::Point point)
    {
        QTimer::singleShot(0, window.get(), [] {
            if (auto* modal = QApplication::activeModalWidget()) {
                modal->close();
            }
        });
        const auto position = canvas->toView(point);
        QMouseEvent press(QEvent::MouseButtonDblClick, position, canvas->mapToGlobal(position), Qt::LeftButton,
                          Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, position, canvas->mapToGlobal(position), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(canvas, &press);
        QCoreApplication::sendEvent(canvas, &release);
    }

    NiceMock<FakeSession> session;
    OscilloscopeSettings scopeSettings;
    OscilloscopeView scopeView;
    ChannelSpectra scopeSpectra{};
    MultimeterSettings meterSettings;
    MultimeterReading meterReading;
};

TEST_F(InstrumentWindowTests, DoubleClickingBothInstrumentsDuringRunOpensBothPanelsWithLiveValues)
{
    session.changeTo(SimulationState::Running);

    doubleClick(scopePosition);
    doubleClick(meterPosition);

    auto* scope = window->findChild<OscilloscopePanel*>();
    auto* meter = window->findChild<MultimeterPanel*>();
    ASSERT_NE(scope, nullptr);
    ASSERT_NE(meter, nullptr);
    EXPECT_TRUE(scope->isVisible());
    EXPECT_TRUE(meter->isVisible());
    const auto* reading = meter->findChild<QLabel*>("reading_label");
    ASSERT_NE(reading, nullptr);
    EXPECT_THAT(reading->text().toStdString(), HasSubstr("3.3 V"));
}

TEST_F(InstrumentWindowTests, DeletingAnInstrumentClosesItsPanel)
{
    doubleClick(scopePosition);
    EXPECT_NE(window->findChild<OscilloscopePanel*>(), nullptr);

    session.removeComponent("XSC1", {{0, 1}, {1}, {0, 4}, {4, 6}, {6, 1}, {12, 1, 13}}, 1);

    const auto* scope = window->findChild<OscilloscopePanel*>();
    EXPECT_TRUE(scope == nullptr || !scope->isVisible());
}

TEST_F(InstrumentWindowTests, SpectrumReadyRefreshesOpenOscilloscopePanel)
{
    doubleClick(scopePosition);
    auto* scope = window->findChild<OscilloscopePanel*>();
    ASSERT_NE(scope, nullptr);
    scopeSettings.spectrum.enabled = true;
    scopeSpectra[0] = zener::calc::Spectrum{.points = 65536,
                                            .resolution = 50000.0 / 65536.0,
                                            .amplitudes = std::vector<double>(32769, 0.0),
                                            .highestPeak = zener::calc::Peak{.frequency = 1000.0, .amplitude = 1.0}};

    session.publish(Event::InstrumentChanged);
    session.publish(Event::SpectrumReady);

    const auto* peak = scope->findChild<QLabel*>("ch1_peak_label");
    ASSERT_NE(peak, nullptr);
    EXPECT_THAT(peak->text().toStdString(), HasSubstr("1 kHz"));
}

TEST_F(InstrumentWindowTests, PanelTitlesNameTheReferences)
{
    session.shownCircuit.components.at(session.shownCircuit.components.size() - 2).reference = "XSC7";
    session.shownCircuit.components.back().reference = "XMM8";

    doubleClick(scopePosition);
    doubleClick(meterPosition);

    const auto* scope = window->findChild<OscilloscopePanel*>();
    const auto* meter = window->findChild<MultimeterPanel*>();
    ASSERT_TRUE(scope != nullptr && meter != nullptr);
    EXPECT_THAT(scope->windowTitle().toStdString(), HasSubstr("XSC7"));
    EXPECT_THAT(meter->windowTitle().toStdString(), HasSubstr("XMM8"));
}

TEST_F(InstrumentWindowTests, DoubleClickingSameInstrumentReusesItsPanel)
{
    doubleClick(scopePosition);
    doubleClick(scopePosition);

    EXPECT_EQ(window->findChildren<OscilloscopePanel*>().size(), 1);
}

TEST_F(InstrumentWindowTests, RunningTicksDoNotQuerySpectraWithoutSpectrumEvent)
{
    session.changeTo(SimulationState::Running);
    doubleClick(scopePosition);
    EXPECT_CALL(session, oscilloscopeSpectra("XSC1")).Times(0);

    window->tick();
    window->tick();
}

}
