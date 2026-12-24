#include <zener/contracts/InvalidFormat.hpp>
#include <zener/library/ComponentLibrary.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <string>

namespace {

namespace fs = std::filesystem;

using ::testing::AnyOf;
using ::testing::HasSubstr;
using zener::contracts::ComponentDescriptor;
using zener::contracts::InvalidFormat;
using zener::contracts::Light;
using zener::contracts::toJson;
using zener::library::ComponentLibrary;

ComponentDescriptor lamp(const std::string& id = "lamp")
{
    return {.id = id,
            .pins = {{.name = "1", .position = {.x = -5080000, .y = 0}},
                     {.name = "2", .position = {.x = 5080000, .y = 0}}},
            .parameters = {{"resistance", 100.0}},
            .model = {"R{ref} {pin.1} {ref}_k {param.resistance}", "V{ref}_sense {ref}_k {pin.2} 0"},
            .control = "V{ref}_control",
            .light = Light{.source = "V{ref}_sense", .nominal_current = 0.02}};
}

class ComponentLibraryTests : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::string pattern = (fs::temp_directory_path() / "zener-library-test-XXXXXX").string();
        ASSERT_NE(mkdtemp(pattern.data()), nullptr);
        directory = pattern;
    }

    void TearDown() override { fs::remove_all(directory); }

    void write(const fs::path& file, const std::string& text) const { std::ofstream(directory / file) << text; }

    std::string loadingError() const
    {
        try {
            const ComponentLibrary library{directory};
        } catch (const InvalidFormat& error) {
            return error.what();
        }
        return "loaded";
    }

    fs::path directory;
};

TEST_F(ComponentLibraryTests, AddedFileIsResolvedAfterLoadingAgain)
{
    write("lamp.json", toJson(lamp()));
    const ComponentLibrary before{directory};
    write("beacon.json", toJson(lamp("beacon")));

    const ComponentLibrary after{directory};

    EXPECT_EQ(before.resolve("beacon"), std::nullopt);
    EXPECT_EQ(after.resolve("beacon"), lamp("beacon"));
    EXPECT_EQ(after.resolve("lamp"), lamp());
}

TEST_F(ComponentLibraryTests, UnknownIdentifierGivesAnEmptyResult)
{
    write("lamp.json", toJson(lamp()));
    const ComponentLibrary library{directory};

    const auto known = library.resolve("lamp");
    const auto unknown = library.resolve("capacitor");

    EXPECT_TRUE(known.has_value());
    EXPECT_FALSE(unknown.has_value());
}

TEST_F(ComponentLibraryTests, OnlyJsonFilesOfTheDirectoryAreRead)
{
    write("lamp.json", toJson(lamp()));
    write("notes.txt", "not a descriptor");
    fs::create_directory(directory / "drafts");
    write("drafts/beacon.json", toJson(lamp("beacon")));

    const ComponentLibrary library{directory};

    EXPECT_TRUE(library.resolve("lamp").has_value());
    EXPECT_FALSE(library.resolve("beacon").has_value());
}

TEST_F(ComponentLibraryTests, MissingDirectoryFailsToLoad)
{
    const auto missing = directory / "missing";

    EXPECT_THROW(ComponentLibrary{missing}, fs::filesystem_error);
}

TEST_F(ComponentLibraryTests, TextThatIsNotJsonFailsNamingTheFile)
{
    write("broken.json", R"({"id":)");

    const auto message = loadingError();

    EXPECT_THAT(message, HasSubstr("broken.json"));
}

TEST_F(ComponentLibraryTests, RepeatedIdentifierFailsNamingItAndAFile)
{
    write("first.json", toJson(lamp()));
    write("second.json", toJson(lamp()));

    const auto message = loadingError();

    EXPECT_THAT(message, HasSubstr("'lamp'"));
    EXPECT_THAT(message, AnyOf(HasSubstr("first.json"), HasSubstr("second.json")));
}

struct InvalidDescriptor {
    std::string name;
    void (*damage)(ComponentDescriptor&);
    std::string culprit;
};

std::ostream& operator<<(std::ostream& stream, const InvalidDescriptor& invalid)
{
    return stream << invalid.name;
}

class InvalidComponentLibraryTests : public ComponentLibraryTests,
                                       public ::testing::WithParamInterface<InvalidDescriptor> {};

TEST_P(InvalidComponentLibraryTests, InvalidDescriptorFailsNamingTheFileAndTheCulprit)
{
    auto descriptor = lamp();
    GetParam().damage(descriptor);
    write("broken.json", toJson(descriptor));

    const auto message = loadingError();

    EXPECT_THAT(message, HasSubstr("broken.json"));
    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, InvalidComponentLibraryTests,
    ::testing::Values(
        InvalidDescriptor{"NoPins", [](auto& broken) { broken.pins.clear(); broken.model.clear(); }, "'pins'"},
        InvalidDescriptor{"RepeatedPin", [](auto& broken) { broken.pins.push_back(broken.pins.front()); }, "'1'"},
        InvalidDescriptor{"UnknownPin", [](auto& broken) { broken.model = {"R{ref} {pin.3} 0 1"}; }, "pin.3"},
        InvalidDescriptor{"UnknownParameter", [](auto& broken) { broken.model = {"{param.power}"}; }, "param.power"},
        InvalidDescriptor{"UnknownKind", [](auto& broken) { broken.model = {"R{colour} 1 0 1"}; }, "colour"},
        InvalidDescriptor{"UnclosedPlaceholder", [](auto& broken) { broken.model = {"R{ref"}; }, "{ref"},
        InvalidDescriptor{"UnknownPlaceholderInControl", [](auto& broken) { broken.control = "V{pin.4}"; }, "pin.4"},
        InvalidDescriptor{"UnknownPlaceholderInWiper", [](auto& broken) { broken.wiper = "V{part}_control"; }, "part"},
        InvalidDescriptor{"UnknownPlaceholderInCurrent", [](auto& broken) { broken.current = "V{pin.6}"; }, "pin.6"},
        InvalidDescriptor{"UnknownPlaceholderInLight", [](auto& broken) { broken.light->source = "V{pin.5}"; }, "pin.5"},
        InvalidDescriptor{"NominalCurrentOfZero", [](auto& broken) { broken.light->nominal_current = 0.0; },
                          "'nominal_current'"},
        InvalidDescriptor{"NegativeNominalCurrent", [](auto& broken) { broken.light->nominal_current = -0.02; },
                          "'nominal_current'"}),
    [](const auto& test) { return test.param.name; });

class PositiveParameterLibraryTests : public ComponentLibraryTests,
                                      public ::testing::WithParamInterface<InvalidDescriptor> {};

TEST_P(PositiveParameterLibraryTests, InvalidListFailsNamingTheFileAndTheParameter)
{
    auto descriptor = lamp();
    descriptor.positive = {"resistance"};
    write("lamp.json", toJson(descriptor));
    const auto validMessage = loadingError();
    GetParam().damage(descriptor);
    write("lamp.json", toJson(descriptor));

    const auto message = loadingError();

    EXPECT_EQ(validMessage, "loaded");
    EXPECT_THAT(message, HasSubstr("lamp.json"));
    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, PositiveParameterLibraryTests,
    ::testing::Values(
        InvalidDescriptor{"UnknownParameter", [](auto& broken) { broken.positive->push_back("resistence"); },
                          "'resistence'"},
        InvalidDescriptor{"DefaultOfZero", [](auto& broken) { broken.parameters["resistance"] = 0.0; },
                          "'resistance'"},
        InvalidDescriptor{"NegativeDefault", [](auto& broken) { broken.parameters["resistance"] = -1.0; },
                          "'resistance'"}),
    [](const auto& test) { return test.param.name; });

class InstrumentLibraryTests : public ComponentLibraryTests,
                               public ::testing::WithParamInterface<InvalidDescriptor> {};

ComponentDescriptor probe()
{
    auto descriptor = lamp("probe");
    descriptor.open_pins = {{"1"}};
    descriptor.grounded_pins = {{"2"}};
    descriptor.instrument = {.kind = "multimeter",
                             .voltages = {"{ref}_v"},
                             .currents = {"V{ref}_sense"},
                             .test_source = "V{ref}_control"};
    return descriptor;
}

TEST_P(InstrumentLibraryTests, InvalidInstrumentFailsNamingTheFileAndTheCulprit)
{
    auto descriptor = probe();
    write("probe.json", toJson(descriptor));
    const auto validMessage = loadingError();
    GetParam().damage(descriptor);
    write("probe.json", toJson(descriptor));

    const auto message = loadingError();

    EXPECT_EQ(validMessage, "loaded");
    EXPECT_THAT(message, HasSubstr("probe.json"));
    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, InstrumentLibraryTests,
    ::testing::Values(
        InvalidDescriptor{"UnknownOpenPin", [](auto& broken) { broken.open_pins = {{"chanel_1"}}; }, "'chanel_1'"},
        InvalidDescriptor{"UnknownGroundedPin", [](auto& broken) { broken.grounded_pins = {{"comon"}}; }, "'comon'"},
        InvalidDescriptor{"UnknownPlaceholderInAVoltage",
                          [](auto& broken) { broken.instrument->voltages = {"{part}_1"}; }, "part"},
        InvalidDescriptor{"UnknownPlaceholderInACurrent",
                          [](auto& broken) { broken.instrument->currents = {"V{pin.7}"}; }, "pin.7"},
        InvalidDescriptor{"UnknownPlaceholderInTheTestSource",
                          [](auto& broken) { broken.instrument->test_source = "V{pin.8}"; }, "pin.8"}),
    [](const auto& test) { return test.param.name; });

class RealPartLibraryTests : public ComponentLibraryTests,
                             public ::testing::WithParamInterface<InvalidDescriptor> {};

ComponentDescriptor ratedLamp()
{
    auto descriptor = lamp();
    descriptor.parameters["power_rating"] = 0.25;
    descriptor.part = {.manufacturer = "Acme", .number = "L-1", .package = "Axial", .datasheet = "https://example.com"};
    descriptor.limits = {{{.name = "voltage", .quantity = "voltage", .pins = {{"1", "2"}}, .maximum = 12.0},
                          {.name = "power",
                           .quantity = "power",
                           .vector = "@r{ref}[p]",
                           .maximum_parameter = "power_rating"}}};
    descriptor.tolerances = {{"resistance", 0.05}};
    descriptor.pads = {{{.pin = "1", .number = "1", .type = "passive"},
                        {.pin = "2", .number = "2", .type = "passive"}}};
    return descriptor;
}

TEST_F(ComponentLibraryTests, RealPartIsResolvedAsWritten)
{
    write("lamp.json", toJson(ratedLamp()));
    const ComponentLibrary library{directory};

    const auto resolved = library.resolve("lamp");

    EXPECT_EQ(resolved, ratedLamp());
}

TEST_P(RealPartLibraryTests, InvalidPartDataFailsNamingTheFileAndTheCulprit)
{
    auto descriptor = ratedLamp();
    write("lamp.json", toJson(descriptor));
    const auto validMessage = loadingError();
    GetParam().damage(descriptor);
    write("lamp.json", toJson(descriptor));

    const auto message = loadingError();

    EXPECT_EQ(validMessage, "loaded");
    EXPECT_THAT(message, HasSubstr("lamp.json"));
    EXPECT_THAT(message, HasSubstr(GetParam().culprit));
}

INSTANTIATE_TEST_SUITE_P(
    EveryRule, RealPartLibraryTests,
    ::testing::Values(
        InvalidDescriptor{"LimitWithoutAMeasurement", [](auto& broken) { broken.limits->front().pins.reset(); },
                          "'voltage'"},
        InvalidDescriptor{"LimitWithTwoMeasurements",
                          [](auto& broken) { broken.limits->front().vector = "@r{ref}[i]"; }, "'voltage'"},
        InvalidDescriptor{"LimitWithOnePin", [](auto& broken) { broken.limits->front().pins = {{"1"}}; },
                          "'voltage'"},
        InvalidDescriptor{"LimitWithoutAMaximum", [](auto& broken) { broken.limits->front().maximum.reset(); },
                          "'voltage'"},
        InvalidDescriptor{"LimitWithTwoMaximums",
                          [](auto& broken) { broken.limits->front().maximum_parameter = "power_rating"; },
                          "'voltage'"},
        InvalidDescriptor{"MaximumOfZero", [](auto& broken) { broken.limits->front().maximum = 0.0; }, "'voltage'"},
        InvalidDescriptor{"NegativeMaximum", [](auto& broken) { broken.limits->front().maximum = -12.0; },
                          "'voltage'"},
        InvalidDescriptor{"UnknownPinInALimit",
                          [](auto& broken) { broken.limits->front().pins = {{"1", "colector"}}; }, "'colector'"},
        InvalidDescriptor{"UnknownPinInAPad", [](auto& broken) { broken.pads->front().pin = "colector"; },
                          "'colector'"},
        InvalidDescriptor{"UnknownParameterInAMaximum",
                          [](auto& broken) { broken.limits->back().maximum_parameter = "resistence"; },
                          "'resistence'"},
        InvalidDescriptor{"UnknownParameterInATolerance",
                          [](auto& broken) { broken.tolerances = {{"resistence", 0.05}}; }, "'resistence'"},
        InvalidDescriptor{"UnknownPlaceholderInAVector",
                          [](auto& broken) { broken.limits->back().vector = "@r{pin.9}[p]"; }, "pin.9"}),
    [](const auto& test) { return test.param.name; });

}
