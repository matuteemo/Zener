#include <zener/library/ComponentLibrary.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace {

using zener::contracts::Pin;
using zener::library::ComponentLibrary;

struct ShippedComponent {
    std::string id;
    std::vector<Pin> pins;
};

std::ostream& operator<<(std::ostream& stream, const ShippedComponent& component)
{
    return stream << component.id;
}

class ShippedComponentLibraryTests : public ::testing::TestWithParam<ShippedComponent> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(ShippedComponentLibraryTests, ComponentHasItsAgreedPins)
{
    const auto& expected = GetParam();

    const auto descriptor = library.resolve(expected.id);

    ASSERT_TRUE(descriptor.has_value());
    EXPECT_EQ(descriptor->pins, expected.pins);
}

TEST_P(ShippedComponentLibraryTests, EveryPinIsOnTheGrid)
{
    constexpr std::int64_t gridPitch = 2540000;

    const auto descriptor = library.resolve(GetParam().id);

    ASSERT_TRUE(descriptor.has_value());
    for (const auto& pin : descriptor->pins) {
        EXPECT_EQ(pin.position.x % gridPitch, 0) << pin.name;
        EXPECT_EQ(pin.position.y % gridPitch, 0) << pin.name;
    }
}

INSTANTIATE_TEST_SUITE_P(
    BaseComponents, ShippedComponentLibraryTests,
    ::testing::Values(
        ShippedComponent{"resistor", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"switch", {{"1", {-5080000, 0}}, {"2", {5080000, 0}}}},
        ShippedComponent{"led", {{"anode", {-5080000, 0}}, {"cathode", {5080000, 0}}}},
        ShippedComponent{"dc_source", {{"positive", {0, -5080000}}, {"negative", {0, 5080000}}}},
        ShippedComponent{"ground", {{"gnd", {0, 0}}}}));

class DefaultsOfShippedComponentLibraryTests : public ::testing::Test {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_F(DefaultsOfShippedComponentLibraryTests, SourceGivesFiveVolts)
{
    const auto source = library.resolve("dc_source");

    ASSERT_TRUE(source.has_value());
    EXPECT_DOUBLE_EQ(source->parameters.at("voltage"), 5.0);
}

TEST_F(DefaultsOfShippedComponentLibraryTests, ResistorHasOneKiloohm)
{
    const auto resistor = library.resolve("resistor");

    ASSERT_TRUE(resistor.has_value());
    EXPECT_DOUBLE_EQ(resistor->parameters.at("resistance"), 1000.0);
}

TEST_F(DefaultsOfShippedComponentLibraryTests, SwitchDeclaresItsControl)
{
    const auto component = library.resolve("switch");

    ASSERT_TRUE(component.has_value());
    EXPECT_TRUE(component->control.has_value());
}

TEST_F(DefaultsOfShippedComponentLibraryTests, LedReachesFullBrightnessAtTwentyMilliamperes)
{
    const auto led = library.resolve("led");

    ASSERT_TRUE(led.has_value());
    ASSERT_TRUE(led->light.has_value());
    EXPECT_DOUBLE_EQ(led->light->nominal_current, 0.02);
}

}
