#include <zener/contracts/InvalidFormat.hpp>
#include <zener/contracts/Placeholders.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace {

using ::testing::HasSubstr;
using zener::contracts::InvalidFormat;
using zener::contracts::replacePlaceholders;

std::optional<std::string> resistorValue(std::string_view name)
{
    static const std::map<std::string, std::string, std::less<>> values{
        {"ref", "R1"}, {"pin.1", "1"}, {"pin.2", "0"}, {"param.resistance", "220"}};
    const auto found = values.find(name);
    return found == values.end() ? std::nullopt : std::optional{found->second};
}

std::string rejectionOf(std::string_view text)
{
    try {
        replacePlaceholders(text, resistorValue);
    } catch (const InvalidFormat& error) {
        return error.what();
    }
    return "accepted";
}

TEST(ContractsPlaceholderTests, EveryPlaceholderIsReplacedByItsValue)
{
    const std::string text = "R{ref} {pin.1} {pin.2} {param.resistance}";

    const auto replaced = replacePlaceholders(text, resistorValue);

    EXPECT_EQ(replaced, "RR1 1 0 220");
}

TEST(ContractsPlaceholderTests, TextAroundAPlaceholderIsKept)
{
    const std::string text = "V{ref}_sense";

    const auto replaced = replacePlaceholders(text, resistorValue);

    EXPECT_EQ(replaced, "VR1_sense");
}

TEST(ContractsPlaceholderTests, TextWithoutPlaceholdersDoesNotChange)
{
    const std::string text = ".temp 27";

    const auto replaced = replacePlaceholders(text, resistorValue);

    EXPECT_EQ(replaced, text);
}

TEST(ContractsPlaceholderTests, PlaceholderWithoutAValueIsRejectedByName)
{
    const std::string text = "R{ref} {pin.1} {pin.3} 220";

    const auto message = rejectionOf(text);

    EXPECT_THAT(message, HasSubstr("pin.3"));
}

TEST(ContractsPlaceholderTests, PlaceholderWithoutAClosingBraceIsRejectedByName)
{
    const std::string text = "R{ref";

    const auto message = rejectionOf(text);

    EXPECT_THAT(message, HasSubstr("{ref"));
}

}
