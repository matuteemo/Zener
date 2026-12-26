#include "FakeSession.hpp"

#include <zener/instruments/Settings.hpp>
#include <zener/ui/MultimeterPanel.hpp>

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <string>
#include <variant>

namespace {

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::Not;
using zener::contracts::ConfigureMultimeter;
using zener::contracts::MultimeterSettings;
using zener::instruments::defaultMultimeter;
using zener::instruments::MultimeterReading;
using zener::instruments::ReadingState;
using zener::ui::MultimeterPanel;
using zener::ui::samples::FakeSession;

class MultimeterPanelTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "multimeter";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    void SetUp() override
    {
        settings = defaultMultimeter();
        reading = {.state = ReadingState::Valid, .direct = 5.0, .alternating = 1.2, .total = 5.14, .sampleRate = 50e3};
        ON_CALL(session, multimeterSettings("XMM1")).WillByDefault([this](const std::string&) { return settings; });
        ON_CALL(session, multimeterReading("XMM1")).WillByDefault([this](const std::string&) { return reading; });
        ON_CALL(session, execute(_)).WillByDefault([this](const zener::contracts::Command& command) {
            session.executed.push_back(command);
            if (session.nextResult.ok()) {
                if (const auto* configured = std::get_if<ConfigureMultimeter>(&command)) {
                    settings = configured->settings;
                }
            }
            return session.nextResult;
        });
        panel = std::make_unique<MultimeterPanel>(session, "XMM1");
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

    void chooseCombo(const char* name, const QString& text)
    {
        auto* box = control<QComboBox>(name);
        ASSERT_NE(box, nullptr) << name;
        const int index = box->findText(text);
        EXPECT_GE(index, 0) << text.toStdString();
        if (index < 0) {
            return;
        }
        box->setCurrentIndex(index);
        emit box->activated(index);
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

    NiceMock<FakeSession> session;
    MultimeterSettings settings;
    MultimeterReading reading;
    std::unique_ptr<MultimeterPanel> panel;
};

TEST_F(MultimeterPanelTests, OffersEveryRequiredControl)
{
    EXPECT_NE(control<QComboBox>("function"), nullptr);
    EXPECT_NE(control<QComboBox>("coupling"), nullptr);
    EXPECT_NE(control<QComboBox>("source"), nullptr);
    EXPECT_NE(control<QLineEdit>("sample_rate"), nullptr);
    EXPECT_NE(control<QLineEdit>("bandwidth"), nullptr);
}

TEST_F(MultimeterPanelTests, VoltageAndCurrentShowDcAcAndTotalReadings)
{
    chooseCombo("coupling", "DC");
    EXPECT_THAT(labelText("reading_label").toStdString(), HasSubstr("5 V"));

    chooseCombo("coupling", "AC");
    EXPECT_THAT(labelText("reading_label").toStdString(), HasSubstr("1.2 V"));

    chooseCombo("coupling", "Total");
    EXPECT_THAT(labelText("reading_label").toStdString(), HasSubstr("5.14 V"));
}

TEST_F(MultimeterPanelTests, ChangingToResistanceDuringRunShowsOhmsAndClearsSource)
{
    session.changeTo(zener::contracts::SimulationState::Running);
    reading = {.state = ReadingState::Valid, .resistance = 10000.0, .sampleRate = 50e3};

    chooseCombo("function", "Resistance");
    panel->refresh();

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<ConfigureMultimeter>(session.executed.front()));
    const auto& configured = std::get<ConfigureMultimeter>(session.executed.front());
    EXPECT_EQ(configured.settings.function, "resistance");
    EXPECT_FALSE(configured.settings.source.has_value());
    EXPECT_THAT(labelText("reading_label").toStdString(), HasSubstr("Ω"));
    EXPECT_FALSE(control<QComboBox>("coupling")->isEnabled());
    EXPECT_FALSE(control<QComboBox>("source")->isEnabled());
}

TEST_F(MultimeterPanelTests, VoltageSourceListWithoutConnectionsOrProbesOffersOnlyNotConnected)
{
    const auto items = comboItems("source");

    EXPECT_EQ(items, (QStringList{"Not connected"}));
}

TEST_F(MultimeterPanelTests, CurrentSourceListWithoutConnectionsOrProbesOffersOnlyNotConnected)
{
    chooseCombo("function", "Current");

    EXPECT_EQ(comboItems("source"), (QStringList{"Not connected"}));
}

TEST_F(MultimeterPanelTests, OverRangeShowsReasonAndNoNumber)
{
    settings.function = "resistance";
    reading = {.state = ReadingState::OverRange, .resistance = 2e8, .sampleRate = 50e3};

    panel->refreshSettings();
    panel->refresh();

    EXPECT_THAT(labelText("reading_label").toLower().toStdString(), HasSubstr("over range"));
    EXPECT_THAT(labelText("reading_label").toStdString(), Not(HasSubstr("200")));
    EXPECT_THAT(labelText("reading_label").toStdString(), Not(HasSubstr("2e")));
}

TEST_F(MultimeterPanelTests, PoweredCircuitShowsReasonAndNoNumber)
{
    settings.function = "resistance";
    reading = {.state = ReadingState::Powered, .resistance = 123.0, .sampleRate = 50e3};

    panel->refreshSettings();
    panel->refresh();

    EXPECT_THAT(labelText("reading_label").toLower().toStdString(), HasSubstr("powered"));
    EXPECT_THAT(labelText("reading_label").toStdString(), Not(HasSubstr("123")));
}

TEST_F(MultimeterPanelTests, RejectedSettingShowsErrorAndPreviousValue)
{
    session.nextResult = {.code = "invalid_setting", .message = "'bandwidth' must be above zero"};
    auto* field = control<QLineEdit>("bandwidth");
    ASSERT_NE(field, nullptr);

    field->setText("-5");
    emit field->editingFinished();

    EXPECT_THAT(labelText("error_label").toStdString(), HasSubstr("bandwidth"));
    EXPECT_TRUE(field->text().isEmpty());
}

}
