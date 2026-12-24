#include <zener/library/ComponentLibrary.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <ostream>
#include <set>
#include <string>

namespace {

using zener::contracts::ComponentDescriptor;
using zener::contracts::Limit;
using zener::library::ComponentLibrary;

struct ShippedPart {
    std::string component;
    std::string number;
};

std::ostream& operator<<(std::ostream& stream, const ShippedPart& part)
{
    return stream << part.component;
}

class PartOfShippedLibraryTests : public ::testing::TestWithParam<ShippedPart> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(PartOfShippedLibraryTests, ComponentNamesItsPart)
{
    const auto descriptor = library.resolve(GetParam().component);

    ASSERT_TRUE(descriptor && descriptor->part);
    EXPECT_EQ(descriptor->part->number, GetParam().number);
    EXPECT_FALSE(descriptor->part->manufacturer.empty());
    EXPECT_FALSE(descriptor->part->package.empty());
    EXPECT_TRUE(descriptor->part->datasheet.starts_with("https://"));
    EXPECT_TRUE(descriptor->sources && !descriptor->sources->empty());
}

TEST_P(PartOfShippedLibraryTests, EveryPinHasItsOwnPad)
{
    const auto descriptor = library.resolve(GetParam().component);

    ASSERT_TRUE(descriptor && descriptor->pads);
    std::set<std::string> pins;
    std::set<std::string> numbers;
    for (const auto& pad : *descriptor->pads) {
        pins.insert(pad.pin);
        numbers.insert(pad.number);
    }
    EXPECT_EQ(descriptor->pads->size(), descriptor->pins.size());
    EXPECT_EQ(pins.size(), descriptor->pins.size());
    EXPECT_EQ(numbers.size(), descriptor->pins.size());
}

INSTANTIATE_TEST_SUITE_P(
    EveryPart, PartOfShippedLibraryTests,
    ::testing::Values(ShippedPart{"diode", "1N4148"}, ShippedPart{"led_red", "WP7113SRD/D"},
                      ShippedPart{"led_yellow", "WP7113YD"}, ShippedPart{"led_green", "WP7113ZGC"},
                      ShippedPart{"led_blue", "WP7113QBC/D"}, ShippedPart{"led_white", "WP7113QWC/D"},
                      ShippedPart{"npn", "2N3904"}, ShippedPart{"pnp", "2N3906"}, ShippedPart{"nmos", "2N7000"},
                      ShippedPart{"pmos", "BS250P"}, ShippedPart{"op_amp", "LM358"},
                      ShippedPart{"instrumentation_amplifier", "AD620"}),
    [](const auto& tested) {
        auto name = tested.param.component;
        std::erase(name, '_');
        return name;
    });

class FittedModelLibraryTests : public ::testing::TestWithParam<std::string> {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(FittedModelLibraryTests, ModelValuesAreOurOwnFit)
{
    const auto descriptor = library.resolve(GetParam());

    ASSERT_TRUE(descriptor && descriptor->sources);
    const auto model = std::ranges::find_if(
        *descriptor->sources, [](const auto& source) { return source.subject.starts_with("model values"); });
    ASSERT_NE(model, descriptor->sources->end());
    EXPECT_EQ(model->origin, "fit");
}

INSTANTIATE_TEST_SUITE_P(EveryModel, FittedModelLibraryTests, ::testing::Values("diode", "npn", "pnp"),
                         [](const auto& tested) { return tested.param; });

struct ShippedLimit {
    std::string component;
    std::string name;
    std::string quantity;
    std::string measured;
    double maximum;
    bool eitherSign;
};

std::ostream& operator<<(std::ostream& stream, const ShippedLimit& limit)
{
    return stream << limit.component << ' ' << limit.name;
}

class LimitOfShippedLibraryTests : public ::testing::TestWithParam<ShippedLimit> {
protected:
    static std::string measuredBy(const Limit& limit)
    {
        return limit.pins ? limit.pins->at(0) + " to " + limit.pins->at(1) : limit.vector.value_or("");
    }

    static double maximumOf(const ComponentDescriptor& descriptor, const Limit& limit)
    {
        return limit.maximum ? *limit.maximum : descriptor.parameters.at(limit.maximum_parameter.value());
    }

    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_P(LimitOfShippedLibraryTests, LimitHasItsMeasurementAndItsMaximum)
{
    const auto& expected = GetParam();

    const auto descriptor = library.resolve(expected.component);

    ASSERT_TRUE(descriptor && descriptor->limits);
    const auto limit = std::ranges::find(*descriptor->limits, expected.name, &Limit::name);
    ASSERT_NE(limit, descriptor->limits->end());
    EXPECT_EQ(limit->quantity, expected.quantity);
    EXPECT_EQ(measuredBy(*limit), expected.measured);
    EXPECT_DOUBLE_EQ(maximumOf(*descriptor, *limit), expected.maximum);
    EXPECT_EQ(limit->either_sign.value_or(false), expected.eitherSign);
}

INSTANTIATE_TEST_SUITE_P(
    EveryLimit, LimitOfShippedLibraryTests,
    ::testing::Values(
        ShippedLimit{"resistor", "power", "power",
                     "@r{ref}[p]", 0.25, false},
        ShippedLimit{"capacitor", "voltage", "voltage",
                     "1 to 2", 25.0, true},
        ShippedLimit{"diode", "reverse_voltage", "voltage",
                     "cathode to anode", 75.0, false},
        ShippedLimit{"diode", "forward_current", "current",
                     "@d{ref}[id]", 0.2, false},
        ShippedLimit{"diode", "power", "power",
                     "@d{ref}[p]", 0.5, false},
        ShippedLimit{"led_red", "reverse_voltage", "voltage",
                     "cathode to anode", 5.0, false},
        ShippedLimit{"led_red", "forward_current", "current",
                     "@d{ref}[id]", 0.03, false},
        ShippedLimit{"led_yellow", "reverse_voltage", "voltage",
                     "cathode to anode", 5.0, false},
        ShippedLimit{"led_yellow", "forward_current", "current",
                     "@d{ref}[id]", 0.03, false},
        ShippedLimit{"led_green", "reverse_voltage", "voltage",
                     "cathode to anode", 5.0, false},
        ShippedLimit{"led_green", "forward_current", "current",
                     "@d{ref}[id]", 0.025, false},
        ShippedLimit{"led_blue", "reverse_voltage", "voltage",
                     "cathode to anode", 5.0, false},
        ShippedLimit{"led_blue", "forward_current", "current",
                     "@d{ref}[id]", 0.03, false},
        ShippedLimit{"led_white", "reverse_voltage", "voltage",
                     "cathode to anode", 5.0, false},
        ShippedLimit{"led_white", "forward_current", "current",
                     "@d{ref}[id]", 0.03, false},
        ShippedLimit{"npn", "collector_emitter_voltage", "voltage",
                     "collector to emitter", 40.0, false},
        ShippedLimit{"npn", "emitter_base_voltage", "voltage",
                     "emitter to base", 6.0, false},
        ShippedLimit{"npn", "collector_current", "current",
                     "@q{ref}[ic]", 0.2, true},
        ShippedLimit{"npn", "power", "power",
                     "@q{ref}[p]", 0.625, false},
        ShippedLimit{"pnp", "emitter_collector_voltage", "voltage",
                     "emitter to collector", 40.0, false},
        ShippedLimit{"pnp", "base_emitter_voltage", "voltage",
                     "base to emitter", 5.0, false},
        ShippedLimit{"pnp", "collector_current", "current",
                     "@q{ref}[ic]", 0.2, true},
        ShippedLimit{"pnp", "power", "power",
                     "@q{ref}[p]", 0.625, false},
        ShippedLimit{"nmos", "drain_source_voltage", "voltage",
                     "drain to source", 60.0, false},
        ShippedLimit{"nmos", "gate_source_voltage", "voltage",
                     "gate to source", 20.0, true},
        ShippedLimit{"nmos", "drain_current", "current",
                     "@m{ref}[id]", 0.2, true},
        ShippedLimit{"nmos", "power", "power",
                     "@m{ref}[p]", 0.35, false},
        ShippedLimit{"pmos", "source_drain_voltage", "voltage",
                     "source to drain", 45.0, false},
        ShippedLimit{"pmos", "gate_source_voltage", "voltage",
                     "gate to source", 20.0, true},
        ShippedLimit{"pmos", "drain_current", "current",
                     "@m{ref}[id]", 0.23, true},
        ShippedLimit{"pmos", "power", "power",
                     "@m{ref}[p]", 0.7, false},
        ShippedLimit{"op_amp", "supply_voltage", "voltage",
                     "positive_supply to negative_supply", 32.0, false},
        ShippedLimit{"op_amp", "non_inverting_below_supply", "voltage",
                     "negative_supply to non_inverting", 0.3, false},
        ShippedLimit{"op_amp", "inverting_below_supply", "voltage",
                     "negative_supply to inverting", 0.3, false},
        ShippedLimit{"instrumentation_amplifier", "supply_voltage", "voltage",
                     "positive_supply to negative_supply", 36.0, false},
        ShippedLimit{"instrumentation_amplifier", "differential_voltage", "voltage",
                     "non_inverting to inverting", 25.0, true}),
    [](const auto& tested) {
        auto name = tested.param.component + tested.param.name;
        std::erase(name, '_');
        return name;
    });

class RatingsOfShippedLibraryTests : public ::testing::Test {
protected:
    const ComponentLibrary library{ZENER_COMPONENTS_DIR};
};

TEST_F(RatingsOfShippedLibraryTests, UserEditsTheRatingsOfTheResistorAndTheCapacitor)
{
    const auto resistor = library.resolve("resistor");
    const auto capacitor = library.resolve("capacitor");

    ASSERT_TRUE(resistor && resistor->limits);
    ASSERT_TRUE(capacitor && capacitor->limits);
    EXPECT_EQ(resistor->limits->front().maximum_parameter, "power_rating");
    EXPECT_EQ(capacitor->limits->front().maximum_parameter, "voltage_rating");
}

TEST_F(RatingsOfShippedLibraryTests, GenericLedHasNoPartAndNoLimits)
{
    const auto led = library.resolve("led");

    ASSERT_TRUE(led.has_value());
    EXPECT_FALSE(led->part.has_value());
    EXPECT_FALSE(led->limits.has_value());
}

}
