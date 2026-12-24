#include <zener/ui/ParameterDialog.hpp>

#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace {

using ::testing::HasSubstr;
using zener::contracts::Component;
using zener::contracts::ComponentDescriptor;
using zener::contracts::Limit;
using zener::contracts::Part;
using zener::contracts::SetParameters;
using zener::ui::ParameterDialog;

const std::string componentId{"5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a01"};

Component componentWith(std::map<std::string, double> parameters)
{
    return {.id = componentId, .library_id = "sample", .reference = "X1", .parameters = std::move(parameters)};
}

class ParameterDialogTests : public ::testing::Test {
protected:
    static QString textOf(const ParameterDialog& dialog, const std::string& parameter)
    {
        const auto* field = dialog.findChild<QLineEdit*>(QString::fromStdString(parameter));
        return field == nullptr ? "no field" : field->text();
    }

    static void write(const ParameterDialog& dialog, const std::string& parameter, const QString& text)
    {
        auto* field = dialog.findChild<QLineEdit*>(QString::fromStdString(parameter));
        ASSERT_NE(field, nullptr) << parameter;
        field->setText(text);
    }

    static QStringList labelsOf(const ParameterDialog& dialog)
    {
        QStringList texts;
        for (const auto* label : dialog.findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        return texts;
    }

    static QPushButton* button(const ParameterDialog& dialog, QDialogButtonBox::StandardButton which)
    {
        const auto* buttons = dialog.findChild<QDialogButtonBox*>();
        return buttons == nullptr ? nullptr : buttons->button(which);
    }

    static void press(const ParameterDialog& dialog, QDialogButtonBox::StandardButton which)
    {
        auto* pressed = button(dialog, which);
        ASSERT_NE(pressed, nullptr);
        pressed->click();
    }

private:
    int argumentCount = 1;
    std::string program = "dialog";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};
};

struct ShownParameter {
    std::string parameter;
    double value;
    QString text;
    QString label;
};

void PrintTo(const ShownParameter& shown, std::ostream* output)
{
    *output << shown.parameter;
}

class ShownParameterDialogTests : public ParameterDialogTests, public ::testing::WithParamInterface<ShownParameter> {};

TEST_P(ShownParameterDialogTests, ParameterShowsItsNameUnitAndValue)
{
    const auto component = componentWith({{GetParam().parameter, GetParam().value}});

    const ParameterDialog dialog(component);

    EXPECT_EQ(textOf(dialog, GetParam().parameter), GetParam().text);
    EXPECT_TRUE(labelsOf(dialog).contains(GetParam().label));
}

INSTANTIATE_TEST_SUITE_P(
    EveryParameter, ShownParameterDialogTests,
    ::testing::Values(ShownParameter{"voltage", 5.0, "5", "Voltage (V)"},
                      ShownParameter{"internal_resistance", 0.1, "0.1", "Internal resistance (Ω)"},
                      ShownParameter{"resistance", 4700.0, "4700", "Resistance (Ω)"},
                      ShownParameter{"closed_resistance", 1.0, "1", "Closed resistance (Ω)"},
                      ShownParameter{"saturation_current", 1e-20, "1e-20", "Saturation current (A)"},
                      ShownParameter{"emission_coefficient", 2.0, "2", "Emission coefficient"},
                      ShownParameter{"series_resistance", 2.0, "2", "Series resistance (Ω)"},
                      ShownParameter{"nominal_current", 0.02, "0.02", "Nominal current (A)"},
                      ShownParameter{"power_rating", 0.25, "0.25", "Power rating (W)"},
                      ShownParameter{"voltage_rating", 50.0, "50", "Voltage rating (V)"},
                      ShownParameter{"emitter_base_breakdown", 6.0, "6", "Emitter-base breakdown voltage (V)"},
                      ShownParameter{"source_drop", 1.3, "1.3", "Output source drop (V)"},
                      ShownParameter{"sink_drop", 0.65, "0.65", "Output sink drop (V)"},
                      ShownParameter{"source_current", 0.04, "0.04", "Output source current (A)"},
                      ShownParameter{"sink_current", 0.02, "0.02", "Output sink current (A)"},
                      ShownParameter{"quiescent_current", 0.00035, "0.00035", "Quiescent current (A)"},
                      ShownParameter{"gain_bandwidth", 12e6, "1.2e+07", "Gain-bandwidth product (Hz)"},
                      ShownParameter{"output_bandwidth", 1e6, "1e+06", "Output bandwidth (Hz)"},
                      ShownParameter{"output_current", 0.018, "0.018", "Output current (A)"},
                      ShownParameter{"output_offset_voltage", 0.0004, "4e-04", "Output offset voltage (V)"},
                      ShownParameter{"gain_of_the_future", 3.0, "3", "gain_of_the_future"}),
    [](const auto& tested) {
        auto name = tested.param.parameter;
        std::erase(name, '_');
        return name;
    });

TEST_F(ParameterDialogTests, ReferenceHasALabelLikeTheParameters)
{
    const ParameterDialog dialog(componentWith({{"voltage", 5.0}}));

    const auto labels = labelsOf(dialog);

    EXPECT_EQ(labels, (QStringList{"Reference", "Voltage (V)"}));
}

TEST_F(ParameterDialogTests, CommandHasOnlyTheValuesThatChanged)
{
    const ParameterDialog dialog(componentWith({{"voltage", 5.0}, {"internal_resistance", 0.1}}));
    write(dialog, "voltage", "9");

    press(dialog, QDialogButtonBox::Ok);

    EXPECT_EQ(dialog.command(), (SetParameters{.component_id = componentId, .parameters = {{"voltage", 9.0}}}));
}

TEST_F(ParameterDialogTests, SameValueWrittenInAnotherWayGivesNoCommand)
{
    const ParameterDialog dialog(componentWith({{"resistance", 1000.0}}));
    write(dialog, "resistance", "1e3");

    press(dialog, QDialogButtonBox::Ok);

    EXPECT_EQ(dialog.result(), QDialog::Accepted);
    EXPECT_EQ(dialog.command(), std::nullopt);
}

TEST_F(ParameterDialogTests, CancelledChangeGivesNoCommand)
{
    const ParameterDialog dialog(componentWith({{"resistance", 1000.0}}));
    write(dialog, "resistance", "4700");

    press(dialog, QDialogButtonBox::Cancel);

    EXPECT_EQ(dialog.command(), std::nullopt);
}

struct InvalidText {
    std::string name;
    QString text;
};

void PrintTo(const InvalidText& invalid, std::ostream* output)
{
    *output << invalid.name;
}

class InvalidTextDialogTests : public ParameterDialogTests, public ::testing::WithParamInterface<InvalidText> {};

TEST_P(InvalidTextDialogTests, TextThatIsNotAFiniteNumberCannotBeAccepted)
{
    const ParameterDialog dialog(componentWith({{"resistance", 1000.0}, {"voltage", 5.0}}));
    const auto* accept = button(dialog, QDialogButtonBox::Ok);
    ASSERT_NE(accept, nullptr);

    write(dialog, "resistance", GetParam().text);
    const bool acceptedWhileInvalid = accept->isEnabled();
    write(dialog, "resistance", "4700");

    EXPECT_FALSE(acceptedWhileInvalid);
    EXPECT_TRUE(accept->isEnabled());
}

INSTANTIATE_TEST_SUITE_P(EveryKind, InvalidTextDialogTests,
                         ::testing::Values(InvalidText{"Empty", ""}, InvalidText{"Word", "abc"},
                                           InvalidText{"Prefix", "4.7k"}, InvalidText{"NotANumber", "nan"},
                                           InvalidText{"Infinity", "inf"}, InvalidText{"TooLarge", "1e999"}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(ParameterDialogTests, DialogWithPartDescriptorShowsPartNumberAndFixedLimits)
{
    const ComponentDescriptor descriptor{
        .id = "op_amp",
        .part = Part{.manufacturer = "Texas Instruments",
                     .number = "LM358",
                     .package = "DIP-8",
                     .datasheet = "https://www.ti.com/lit/ds/symlink/lm358.pdf"},
        .limits = std::vector<Limit>{Limit{.name = "supply_voltage", .quantity = "voltage", .maximum = 32.0}}};
    const auto component = componentWith({{"gain", 100000.0}});

    const ParameterDialog dialog(component, descriptor);
    const auto joined = labelsOf(dialog).join("\n").toStdString();

    EXPECT_THAT(joined, HasSubstr("LM358"));
    EXPECT_THAT(joined, HasSubstr("32 V"));
}

TEST_F(ParameterDialogTests, DialogWithParameterBackedLimitShowsCurrentComponentRating)
{
    const ComponentDescriptor descriptor{
        .id = "resistor",
        .part = Part{.manufacturer = "Yageo", .number = "CFR-25JB", .package = "Axial", .datasheet = "https://example.invalid"},
        .limits = std::vector<Limit>{Limit{.name = "power", .quantity = "power", .maximum_parameter = "power_rating"}}};
    const auto component = componentWith({{"resistance", 1000.0}, {"power_rating", 0.25}});

    const ParameterDialog dialog(component, descriptor);
    const auto joined = labelsOf(dialog).join("\n").toStdString();

    EXPECT_THAT(joined, HasSubstr("CFR-25JB"));
    EXPECT_THAT(joined, HasSubstr("250 mW"));
}

TEST_F(ParameterDialogTests, DialogWithoutLimitsStatesComponentHasNoRatings)
{
    const ComponentDescriptor descriptor{.id = "led"};
    const auto component = componentWith({{"nominal_current", 0.02}});

    const ParameterDialog dialog(component, descriptor);
    const auto joined = labelsOf(dialog).join("\n").toLower().toStdString();

    EXPECT_THAT(joined, HasSubstr("no ratings"));
}

}
