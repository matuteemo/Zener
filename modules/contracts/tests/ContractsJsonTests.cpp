#include "SampleFormats.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <ostream>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace {

namespace samples = zener::contracts::samples;

using ::testing::HasSubstr;
using zener::contracts::Command;
using zener::contracts::InvalidFormat;
using zener::contracts::readCircuit;
using zener::contracts::readCommand;
using zener::contracts::readCommands;
using zener::contracts::readComponentDescriptor;
using zener::contracts::toJson;

std::string rejectionOf(const std::function<void()>& action)
{
    try {
        action();
    } catch (const InvalidFormat& error) {
        return error.what();
    }
    return "accepted";
}

class ContractsCommandRoundTripTests : public ::testing::TestWithParam<samples::NamedCommand> {};

TEST_P(ContractsCommandRoundTripTests, CommandReadsBackAsAnEqualValue)
{
    const auto& command = GetParam().command;

    const auto readBack = readCommand(toJson(command));

    EXPECT_EQ(readBack, command);
}

INSTANTIATE_TEST_SUITE_P(EveryCommand, ContractsCommandRoundTripTests,
                         ::testing::ValuesIn(samples::everyCommand()));

class ContractsCoordinateTests : public ::testing::TestWithParam<std::int64_t> {};

TEST_P(ContractsCoordinateTests, CoordinateSurvivesARoundTrip)
{
    auto command = samples::placeComponent();
    command.position.x = GetParam();

    const auto readBack = readCommand(toJson(command));

    EXPECT_EQ(readBack, Command{command});
}

INSTANTIATE_TEST_SUITE_P(BeyondDoublePrecision, ContractsCoordinateTests,
                         ::testing::Values(9007199254740993, std::numeric_limits<std::int64_t>::max(),
                                           std::numeric_limits<std::int64_t>::min()));

class ContractsRotationTests : public ::testing::TestWithParam<std::int64_t> {};

TEST_P(ContractsRotationTests, RightAngleSurvivesARoundTrip)
{
    auto command = samples::placeComponent();
    command.rotation = GetParam();

    const auto readBack = readCommand(toJson(command));

    EXPECT_EQ(readBack, Command{command});
}

INSTANTIATE_TEST_SUITE_P(EveryRightAngle, ContractsRotationTests, ::testing::Values(0, 90, 180, 270));

TEST(ContractsJsonTests, CircuitReadsBackAsAnEqualValue)
{
    const auto circuit = samples::circuit();

    const auto readBack = readCircuit(toJson(circuit));

    EXPECT_EQ(readBack, circuit);
}

std::vector<std::string> linesOf(const std::string& text)
{
    std::istringstream stream{text};
    std::vector<std::string> lines;
    for (std::string line; std::getline(stream, line);) {
        lines.push_back(line);
    }
    return lines;
}

TEST(ContractsJsonTests, ChangedValueChangesOnlyItsLine)
{
    auto circuit = samples::circuit();
    auto expected = linesOf(toJson(circuit));
    const auto changed = std::ranges::find_if(
        expected, [](const std::string& line) { return line.ends_with("\"resistance\": 220.0"); });
    ASSERT_NE(changed, expected.end());
    changed->replace(changed->find("220.0"), 5, "470.0");

    circuit.components.front().parameters["resistance"] = 470.0;
    const auto lines = linesOf(toJson(circuit));

    EXPECT_EQ(lines, expected);
}

TEST(ContractsJsonTests, PlainDescriptorReadsBackWithoutOptionalFields)
{
    const auto descriptor = samples::plainDescriptor();

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_EQ(readBack, descriptor);
    EXPECT_FALSE(readBack.current.has_value());
}

TEST(ContractsJsonTests, DescriptorWithCurrentReadsBackEqual)
{
    auto descriptor = samples::plainDescriptor();
    descriptor.current = "V{ref}_sense";

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_EQ(readBack, descriptor);
    EXPECT_EQ(readBack.current, "V{ref}_sense");
}

TEST(ContractsJsonTests, DescriptorWithEveryFieldReadsBackAsAnEqualValue)
{
    const auto descriptor = samples::descriptorWithEveryField();

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_EQ(readBack, descriptor);
}

TEST(ContractsJsonTests, CommandListKeepsItsOrder)
{
    const std::string text = R"([{"type":"stop_simulation"},{"type":"start_simulation"}])";

    const auto commands = readCommands(text);

    ASSERT_EQ(commands.size(), 2U);
    EXPECT_TRUE(std::holds_alternative<zener::contracts::StopSimulation>(commands[0]));
    EXPECT_TRUE(std::holds_alternative<zener::contracts::StartSimulation>(commands[1]));
}

TEST(ContractsJsonTests, CommandListWithAnInvalidCommandIsRejected)
{
    const std::string text = R"([{"type":"start_simulation"},{"type":"stop_simulation","delay":1}])";

    const auto message = rejectionOf([&] { readCommands(text); });

    EXPECT_THAT(message, HasSubstr("'delay'"));
}

TEST(ContractsJsonTests, CommandListThatIsNotAnArrayIsRejected)
{
    const std::string text = R"({"type":"start_simulation"})";

    EXPECT_THROW(readCommands(text), InvalidFormat);
}

TEST(ContractsJsonTests, TextThatIsNotJsonIsRejected)
{
    const std::string text = R"({"type":)";

    EXPECT_THROW(readCommand(text), InvalidFormat);
}

struct InvalidCommand {
    std::string name;
    std::string text;
    std::string culprit;
};

std::ostream& operator<<(std::ostream& stream, const InvalidCommand& invalid)
{
    return stream << invalid.name;
}

std::string placeWith(const std::string& id, const std::string& x, const std::string& rotation,
                      const std::string& extra = R"("reference":"R1",)")
{
    return R"({"type":"place_component",)" + extra + R"("library_id":"resistor","parameters":{},"id":)" + id +
           R"(,"position":{"x":)" + x + R"(,"y":0},"rotation":)" + rotation + "}";
}

const std::string validId = "\"" + samples::componentId + "\"";

class ContractsRejectionTests : public ::testing::TestWithParam<InvalidCommand> {};

TEST_P(ContractsRejectionTests, InvalidCommandIsRejectedNamingTheCulprit)
{
    const auto& invalid = GetParam();

    const auto message = rejectionOf([&] { readCommand(invalid.text); });

    EXPECT_THAT(message, HasSubstr(invalid.culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, ContractsRejectionTests,
    ::testing::Values(
        InvalidCommand{"MissingField", placeWith(validId, "0", "0", ""), "'reference'"},
        InvalidCommand{"UnknownField", placeWith(validId, "0", "0", R"("reference":"R1","colour":1,)"), "'colour'"},
        InvalidCommand{"WrongType", placeWith(validId, "0", "0", R"("reference":7,)"), "'reference'"},
        InvalidCommand{"FractionalCoordinate", placeWith(validId, "2.5", "0"), "'x'"},
        InvalidCommand{"CoordinateAboveRange", placeWith(validId, "9223372036854775808", "0"), "'x'"},
        InvalidCommand{"CoordinateBelowRange", placeWith(validId, "-9223372036854775809", "0"), "'x'"},
        InvalidCommand{"RotationOf45", placeWith(validId, "0", "45"), "'rotation'"},
        InvalidCommand{"RotationOf360", placeWith(validId, "0", "360"), "'rotation'"},
        InvalidCommand{"IdentifierThatIsNotAUuid", placeWith(R"("abc")", "0", "0"), "'id'"},
        InvalidCommand{"UnknownCommand", R"({"type":"explode"})", "'explode'"},
        InvalidCommand{"MissingType", R"({"closed":true})", "'type'"}),
    [](const auto& test) { return test.param.name; });

INSTANTIATE_TEST_SUITE_P(
    EditingCommands, ContractsRejectionTests,
    ::testing::Values(
        InvalidCommand{"MovedElementThatIsNotAUuid",
                       R"({"type":"move_elements","element_ids":[)" + validId + R"(,"abc"],"offset":{"x":0,"y":0}})",
                       "'element_ids'"},
        InvalidCommand{"DeletedElementThatIsNotAUuid", R"({"type":"delete_elements","element_ids":["abc"]})",
                       "'element_ids'"},
        InvalidCommand{"EditedComponentThatIsNotAUuid",
                       R"({"type":"set_parameters","component_id":"abc","parameters":{}})", "'component_id'"}),
    [](const auto& test) { return test.param.name; });

INSTANTIATE_TEST_SUITE_P(
    WiperCommand, ContractsRejectionTests,
    ::testing::Values(
        InvalidCommand{"MissingPosition", R"({"type":"set_wiper","component_id":)" + validId + "}", "'position'"},
        InvalidCommand{"WiperOfAComponentThatIsNotAUuid",
                       R"({"type":"set_wiper","component_id":"abc","position":0.5})", "'component_id'"}),
    [](const auto& test) { return test.param.name; });

INSTANTIATE_TEST_SUITE_P(
    ProbeCommands, ContractsRejectionTests,
    ::testing::Values(
        InvalidCommand{"PlacedProbeThatIsNotAUuid",
                       R"({"type":"place_probe","id":"abc","reference":"TP1","position":{"x":0,"y":0}})", "'id'"},
        InvalidCommand{"TargetWithoutAPin",
                       R"({"type":"place_probe","id":)" + validId +
                           R"(,"reference":"TP1","target":{"component_id":)" + validId + "}}",
                       "'pin'"},
        InvalidCommand{"MovedProbeThatIsNotAUuid",
                       R"({"type":"move_probe","probe_id":"abc","position":{"x":0,"y":0}})", "'probe_id'"},
        InvalidCommand{"MissingLabel", R"({"type":"set_probe_label","probe_id":)" + validId + "}", "'label'"},
        InvalidCommand{"ObservedProbeThatIsNotAUuid",
                       R"({"type":"configure_multimeter","component_id":)" + validId +
                           R"(,"settings":{"function":"voltage","sample_rate":10000,"probe_id":"abc"}})",
                       "'probe_id'"}),
    [](const auto& test) { return test.param.name; });

TEST(ContractsJsonTests, CircuitWithProbesReadsBackAsAnEqualValue)
{
    const auto circuit = samples::circuitWithProbes();

    const auto readBack = readCircuit(toJson(circuit));

    EXPECT_EQ(readBack, circuit);
}

TEST(ContractsJsonTests, DescriptorWithoutWiperReadsBackWithoutIt)
{
    const auto descriptor = samples::plainDescriptor();

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_FALSE(readBack.wiper.has_value());
}

class ContractsNonFiniteTests : public ::testing::TestWithParam<double> {};

TEST_P(ContractsNonFiniteTests, NonFiniteParameterIsNotWritten)
{
    auto command = samples::placeComponent();
    command.parameters["resistance"] = GetParam();

    const auto message = rejectionOf([&] { toJson(command); });

    EXPECT_THAT(message, HasSubstr("'resistance'"));
}

INSTANTIATE_TEST_SUITE_P(EveryNonFiniteValue, ContractsNonFiniteTests,
                         ::testing::Values(std::numeric_limits<double>::quiet_NaN(),
                                           std::numeric_limits<double>::infinity(),
                                           -std::numeric_limits<double>::infinity()));

TEST(ContractsJsonTests, InvalidRotationIsNotWritten)
{
    auto command = samples::placeComponent();
    command.rotation = 45;

    const auto message = rejectionOf([&] { toJson(command); });

    EXPECT_THAT(message, HasSubstr("'rotation'"));
}

TEST(ContractsJsonTests, CircuitWithInstrumentsReadsBackAsAnEqualValue)
{
    const auto circuit = samples::circuitWithInstruments();

    const auto readBack = readCircuit(toJson(circuit));

    EXPECT_EQ(readBack, circuit);
    EXPECT_FALSE(readBack.components.front().multimeter.has_value());
}

TEST(ContractsJsonTests, DescriptorWithoutAnInstrumentReadsBackWithoutIt)
{
    const auto readBack = readComponentDescriptor(toJson(samples::plainDescriptor()));

    EXPECT_FALSE(readBack.instrument.has_value());
    EXPECT_FALSE(readBack.open_pins.has_value());
    EXPECT_FALSE(readBack.grounded_pins.has_value());
}

struct InvalidChoice {
    std::string name;
    std::function<std::string()> write;
    std::string culprit;
};

std::ostream& operator<<(std::ostream& stream, const InvalidChoice& invalid)
{
    return stream << invalid.name;
}

std::string writeOscilloscope(const std::function<void(zener::contracts::Trigger&)>& change)
{
    auto settings = samples::oscilloscopeSettings();
    change(settings.trigger);
    return toJson(zener::contracts::ConfigureOscilloscope{.component_id = samples::componentId, .settings = settings});
}

std::string writeMultimeter(const std::string& function)
{
    auto settings = samples::multimeterSettings();
    settings.function = function;
    return toJson(zener::contracts::ConfigureMultimeter{.component_id = samples::componentId, .settings = settings});
}

class ContractsChoiceTests : public ::testing::TestWithParam<InvalidChoice> {};

TEST_P(ContractsChoiceTests, UnknownChoiceIsRejectedNamingItsField)
{
    const auto message = rejectionOf([] { GetParam().write(); });

    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryChoice, ContractsChoiceTests,
    ::testing::Values(
        InvalidChoice{"Slope", [] { return writeOscilloscope([](auto& trigger) { trigger.slope = "sideways"; }); },
                      "'slope'"},
        InvalidChoice{"Mode", [] { return writeOscilloscope([](auto& trigger) { trigger.mode = "single"; }); },
                      "'mode'"},
        InvalidChoice{"Channel", [] { return writeOscilloscope([](auto& trigger) { trigger.channel = 3; }); },
                      "'channel'"},
        InvalidChoice{"Function", [] { return writeMultimeter("capacitance"); }, "'function'"}),
    [](const auto& test) { return test.param.name; });

TEST(ContractsJsonTests, DescriptorWithARealPartReadsBackAsAnEqualValue)
{
    const auto descriptor = samples::descriptorWithARealPart();

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_EQ(readBack, descriptor);
}

TEST(ContractsJsonTests, DescriptorWithoutARealPartReadsBackWithoutIt)
{
    const auto readBack = readComponentDescriptor(toJson(samples::plainDescriptor()));

    EXPECT_FALSE(readBack.part.has_value());
    EXPECT_FALSE(readBack.limits.has_value());
    EXPECT_FALSE(readBack.tolerances.has_value());
    EXPECT_FALSE(readBack.pads.has_value());
    EXPECT_FALSE(readBack.sources.has_value());
}

class ContractsPadTypeTests : public ::testing::TestWithParam<std::string> {};

TEST_P(ContractsPadTypeTests, ElectricalTypeSurvivesARoundTrip)
{
    auto descriptor = samples::descriptorWithARealPart();
    descriptor.pads->front().type = GetParam();

    const auto readBack = readComponentDescriptor(toJson(descriptor));

    EXPECT_EQ(readBack, descriptor);
}

INSTANTIATE_TEST_SUITE_P(EveryElectricalType, ContractsPadTypeTests,
                         ::testing::Values("input", "output", "bidirectional", "tri_state", "passive", "free",
                                           "unspecified", "power_in", "power_out", "open_collector",
                                           "open_emitter", "no_connect"),
                         [](const auto& test) { return test.param; });

TEST(ContractsJsonTests, UnknownElectricalTypeIsRejectedWhenRead)
{
    const std::string known = "\"passive\"";
    auto text = toJson(samples::descriptorWithARealPart());
    text.replace(text.find(known), known.size(), "\"supply\"");

    const auto message = rejectionOf([&] { readComponentDescriptor(text); });

    EXPECT_THAT(message, HasSubstr("'type'"));
}

std::string writeRealPart(const std::function<void(zener::contracts::ComponentDescriptor&)>& change)
{
    auto descriptor = samples::descriptorWithARealPart();
    change(descriptor);
    return toJson(descriptor);
}

INSTANTIATE_TEST_SUITE_P(
    RealPartChoices, ContractsChoiceTests,
    ::testing::Values(
        InvalidChoice{"ElectricalType",
                      [] { return writeRealPart([](auto& part) { part.pads->front().type = "supply"; }); },
                      "'type'"},
        InvalidChoice{"Quantity",
                      [] { return writeRealPart([](auto& part) { part.limits->front().quantity = "heat"; }); },
                      "'quantity'"},
        InvalidChoice{"Origin",
                      [] { return writeRealPart([](auto& part) { part.sources->front().origin = "rumor"; }); },
                      "'origin'"}),
    [](const auto& test) { return test.param.name; });

TEST(ContractsJsonTests, CommandWithAntiAliasReadsBackAsAnEqualValue)
{
    const auto command = samples::configureWithAntiAlias();

    const auto readBack = readCommand(toJson(command));

    const auto& spectrum = std::get<zener::contracts::ConfigureOscilloscope>(readBack).settings.spectrum;
    EXPECT_EQ(readBack, command);
    EXPECT_TRUE(spectrum.anti_alias);
    EXPECT_EQ(spectrum.oversampling, 8);
}

TEST(ContractsJsonTests, CircuitWithAntiAliasReadsBackAsAnEqualValue)
{
    const auto circuit = samples::circuitWithAntiAlias();

    const auto readBack = readCircuit(toJson(circuit));

    EXPECT_EQ(readBack, circuit);
}

std::string withRenamedField(std::string text, const std::string& field)
{
    const auto name = "\"" + field + "\"";
    const auto position = text.find(name);
    return position == std::string::npos ? text : text.replace(position, name.size(), "\"renamed\"");
}

class ContractsAntiAliasFieldTests : public ::testing::TestWithParam<std::string> {};

TEST_P(ContractsAntiAliasFieldTests, CommandWithoutTheFieldIsRejectedNamingIt)
{
    const auto text = withRenamedField(toJson(samples::configureWithAntiAlias()), GetParam());

    const auto message = rejectionOf([&] { readCommand(text); });

    EXPECT_THAT(message, HasSubstr("'" + GetParam() + "'"));
}

TEST_P(ContractsAntiAliasFieldTests, CircuitWithoutTheFieldIsRejectedNamingIt)
{
    const auto text = withRenamedField(toJson(samples::circuitWithAntiAlias()), GetParam());

    const auto message = rejectionOf([&] { readCircuit(text); });

    EXPECT_THAT(message, HasSubstr("'" + GetParam() + "'"));
}

INSTANTIATE_TEST_SUITE_P(EveryField, ContractsAntiAliasFieldTests, ::testing::Values("anti_alias", "oversampling"),
                         [](const auto& test) { return test.param == "oversampling" ? "Factor" : "Filter"; });

}
