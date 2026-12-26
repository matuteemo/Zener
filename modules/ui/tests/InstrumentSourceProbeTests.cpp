#include "FakeSession.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/ui/MultimeterPanel.hpp>
#include <zener/ui/OscilloscopePanel.hpp>
#include <zener/ui/RotaryKnob.hpp>

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QStringList>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <variant>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using zener::contracts::ChannelSource;
using zener::contracts::ComponentPin;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::ConfigureOscilloscope;
using zener::contracts::MultimeterSettings;
using zener::contracts::OscilloscopeSettings;
using zener::contracts::Probe;
using zener::instruments::defaultMultimeter;
using zener::instruments::defaultOscilloscope;
using zener::instruments::MultimeterReading;
using zener::instruments::OscilloscopeView;
using zener::instruments::ReadingState;
using zener::session::ChannelSpectra;
using zener::ui::MultimeterPanel;
using zener::ui::OscilloscopePanel;
using zener::ui::RotaryKnob;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;

QStringList itemsOf(const QWidget& parent, const char* name)
{
    QStringList items;
    if (const auto* box = parent.findChild<QComboBox*>(name)) {
        for (int index = 0; index < box->count(); ++index) {
            items.append(box->itemText(index));
        }
    }
    return items;
}

void chooseItem(QWidget& parent, const char* name, const QString& text)
{
    auto* box = parent.findChild<QComboBox*>(name);
    ASSERT_NE(box, nullptr) << name;
    const int index = box->findText(text);
    ASSERT_GE(index, 0) << text.toStdString();
    box->setCurrentIndex(index);
    emit box->activated(index);
}

class InstrumentSourceProbeTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "instrument_sources";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        scopeSettings = defaultOscilloscope();
        meterSettings = defaultMultimeter();
        scopeView = {.start = 0.0, .end = 0.01, .triggerTime = 0.005, .sampleRate = 50e3};
        meterReading = {.state = ReadingState::Valid, .direct = 2.5, .total = 2.5, .sampleRate = 50e3};
        session.shownCircuit.components.push_back(
            {.id = "XSC1",
             .library_id = "oscilloscope",
             .reference = "XSC1",
             .position = at(-6, 8),
             .parameters = {{"input_resistance", 1e7}},
             .pins = {{.name = "channel_1", .position = at(-9, 7)},
                      {.name = "channel_2", .position = at(-9, 9)},
                      {.name = "reference", .position = at(-6, 11)}}});
        session.shownCircuit.components.push_back(
            {.id = "XMM1",
             .library_id = "multimeter",
             .reference = "XMM1",
             .position = at(6, 8),
             .parameters = {{"input_resistance", 1e7}, {"shunt_resistance", 0.01}},
             .pins = {{.name = "ampere", .position = at(4, 11)},
                      {.name = "common", .position = at(6, 11)},
                      {.name = "volt_ohm", .position = at(8, 11)}}});
        session.shownNets.componentPins.push_back({20, 21, 1});
        session.shownNets.componentPins.push_back({22, 1, 23});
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
        ON_CALL(session, execute(_)).WillByDefault([this](const zener::contracts::Command& command) {
            session.executed.push_back(command);
            if (const auto* scope = std::get_if<ConfigureOscilloscope>(&command)) {
                scopeSettings = scope->settings;
            } else if (const auto* meter = std::get_if<ConfigureMultimeter>(&command)) {
                meterSettings = meter->settings;
            }
            return session.nextResult;
        });
    }

    void addProbe(Probe probe, std::optional<std::size_t> net)
    {
        if (!session.shownCircuit.probes) {
            session.shownCircuit.probes.emplace();
        }
        session.shownCircuit.probes->push_back(std::move(probe));
        session.shownNets.probes.push_back(net);
    }

    NiceMock<FakeSession> session;
    OscilloscopeSettings scopeSettings;
    OscilloscopeView scopeView;
    ChannelSpectra scopeSpectra{};
    MultimeterSettings meterSettings;
    MultimeterReading meterReading;
};

struct MultimeterFunctionCase {
    std::string name;
    QString functionLabel;
    QStringList expectedSources;
};

void PrintTo(const MultimeterFunctionCase& tested, std::ostream* output)
{
    *output << tested.name;
}

class MultimeterProbeFilterTests : public InstrumentSourceProbeTests,
                                   public ::testing::WithParamInterface<MultimeterFunctionCase> {};

TEST_P(MultimeterProbeFilterTests, OffersOnlyProbesMatchingSelectedFunction)
{
    addProbe({.id = "PV", .reference = "TP1", .label = "V_out", .position = at(8, -2)}, 6);
    addProbe({.id = "PI", .reference = "TP2", .label = "I_led", .target = ComponentPin{"D1", "anode"}}, std::nullopt);
    MultimeterPanel panel(session, "XMM1");

    chooseItem(panel, "function", GetParam().functionLabel);

    EXPECT_EQ(itemsOf(panel, "source"), GetParam().expectedSources);
}

INSTANTIATE_TEST_SUITE_P(
    ByFunction, MultimeterProbeFilterTests,
    ::testing::Values(MultimeterFunctionCase{"Voltage", "Voltage", {"Not connected", "V_out"}},
                      MultimeterFunctionCase{"Current", "Current", {"Not connected", "I_led"}},
                      MultimeterFunctionCase{"Resistance", "Resistance", {"Not connected"}}),
    [](const auto& tested) { return tested.param.name; });

TEST_F(InstrumentSourceProbeTests, OscilloscopeWiredChannelListsOtherPinsOnItsNetFirst)
{
    session.shownCircuit.components.push_back(
        {.id = "C1",
         .library_id = "capacitor",
         .reference = "C1",
         .position = at(8, 2),
         .pins = {{.name = "1", .position = at(8, 0)}, {.name = "2", .position = at(8, 4)}}});
    session.shownNets.componentPins.push_back({6, 1});
    session.shownNets.componentPins[5][0] = 6;

    OscilloscopePanel panel(session, "XSC1");

    EXPECT_EQ(itemsOf(panel, "ch1_source"), (QStringList{"Wired: R1.2, D1.anode, C1.1"}));
    EXPECT_EQ(itemsOf(panel, "ch2_source"), (QStringList{"Not connected"}));
}

TEST_F(InstrumentSourceProbeTests, OscilloscopeOffersOnlyWiredPinAndReadableProbes)
{
    addProbe({.id = "PV", .reference = "TP1", .label = "V_out", .position = at(8, -2)}, 6);
    addProbe({.id = "PG", .reference = "TP2", .position = at(0, 2)}, 1);
    addProbe({.id = "PL", .reference = "TP3", .position = at(0, -10)}, std::nullopt);
    addProbe({.id = "PF", .reference = "TP4", .position = at(0, -12)}, 99);
    addProbe({.id = "PI", .reference = "TP5", .label = "I_led", .target = ComponentPin{"D1", "anode"}}, std::nullopt);

    OscilloscopePanel panel(session, "XSC1");

    EXPECT_EQ(itemsOf(panel, "ch1_source"), (QStringList{"Not connected", "V_out", "TP2", "I_led"}));
}

TEST_F(InstrumentSourceProbeTests, ChoosingCurrentProbeOnOscilloscopeEmitsProbeIdAndUsesAmperes)
{
    addProbe({.id = "PI", .reference = "TP1", .label = "I_led", .target = ComponentPin{"D1", "anode"}}, std::nullopt);
    OscilloscopePanel panel(session, "XSC1");

    chooseItem(panel, "ch1_source", "I_led");

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureOscilloscope>(session.executed.front()));
    const auto& channel = std::get<ConfigureOscilloscope>(session.executed.front()).settings.channel_1;
    EXPECT_EQ(channel.probe_id, std::optional<std::string>{"PI"});
    EXPECT_FALSE(channel.source.has_value());
    const auto* knob = panel.findChild<RotaryKnob*>("ch1_volts_per_division");
    ASSERT_NE(knob, nullptr);
    EXPECT_THAT(knob->formattedValue().toStdString(), HasSubstr("A"));
}

TEST_F(InstrumentSourceProbeTests, LegacyNonProbeSourceStaysChosenUntilUserSwitchesAway)
{
    scopeSettings.channel_1.source = ChannelSource{.component_id = "R1", .pin = "2"};
    OscilloscopePanel panel(session, "XSC1");
    const auto* sourceBox = panel.findChild<QComboBox*>("ch1_source");
    ASSERT_NE(sourceBox, nullptr);
    const auto initialText = sourceBox->currentText();

    chooseItem(panel, "ch1_source", "Not connected");

    EXPECT_EQ(initialText, "V(R1.2, D1.anode)");
    EXPECT_EQ(itemsOf(panel, "ch1_source"), (QStringList{"Not connected"}));
}

TEST_F(InstrumentSourceProbeTests, OscilloscopeShowsUpdatedProbeLabelAsChosenSource)
{
    addProbe({.id = "P1", .reference = "TP1", .position = at(8, -2)}, 6);
    scopeSettings.channel_1.probe_id = "P1";
    OscilloscopePanel panel(session, "XSC1");

    session.shownCircuit.probes->front().label = "V_out";
    panel.refreshSettings();

    const auto* sourceBox = panel.findChild<QComboBox*>("ch1_source");
    ASSERT_NE(sourceBox, nullptr);
    EXPECT_EQ(sourceBox->currentText(), "V_out");
}

TEST_F(InstrumentSourceProbeTests, OscilloscopeKeepsLooseProbeChosenAndReportsNotConnected)
{
    addProbe({.id = "P1", .reference = "TP1", .label = "V_out", .position = at(8, -2)}, 6);
    scopeSettings.channel_1.probe_id = "P1";
    OscilloscopePanel panel(session, "XSC1");

    session.shownNets.probes[0].reset();
    panel.refreshSettings();
    panel.refresh();

    const auto* sourceBox = panel.findChild<QComboBox*>("ch1_source");
    const auto* notice = panel.findChild<QLabel*>("notice_label");
    ASSERT_NE(sourceBox, nullptr);
    ASSERT_NE(notice, nullptr);
    EXPECT_EQ(sourceBox->currentText(), "V_out");
    EXPECT_THAT(notice->text().toLower().toStdString(), HasSubstr("not connected"));
}

TEST_F(InstrumentSourceProbeTests, ChoosingMultimeterProbeEmitsProbeIdAndResistanceClearsIt)
{
    addProbe({.id = "PV", .reference = "TP1", .label = "V_out", .position = at(8, -2)}, 6);
    MultimeterPanel panel(session, "XMM1");

    chooseItem(panel, "source", "V_out");
    const auto selectedProbe = meterSettings.probe_id;
    chooseItem(panel, "function", "Resistance");

    EXPECT_EQ(selectedProbe, std::optional<std::string>{"PV"});
    EXPECT_FALSE(meterSettings.probe_id.has_value());
    EXPECT_FALSE(meterSettings.source.has_value());
}

TEST_F(InstrumentSourceProbeTests, MultimeterKeepsLooseProbeChosenAndReportsNotConnected)
{
    addProbe({.id = "PV", .reference = "TP1", .label = "V_out", .position = at(8, -2)}, 6);
    meterSettings.probe_id = "PV";
    MultimeterPanel panel(session, "XMM1");

    session.shownNets.probes[0].reset();
    panel.refreshSettings();
    panel.refresh();

    const auto* sourceBox = panel.findChild<QComboBox*>("source");
    const auto* state = panel.findChild<QLabel*>("state_label");
    ASSERT_NE(sourceBox, nullptr);
    ASSERT_NE(state, nullptr);
    EXPECT_EQ(sourceBox->currentText(), "V_out");
    EXPECT_THAT(state->text().toLower().toStdString(), HasSubstr("not connected"));
}

}
