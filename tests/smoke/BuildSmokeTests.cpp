#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

TEST(BuildSmoke, GoogleTestRuns)
{
    EXPECT_EQ(1 + 1, 2);
}

TEST(BuildSmoke, JsonRoundTrip)
{
    const nlohmann::json original = {{"name", "zener"}, {"version", 1}, {"values", {1.5, 2.5}}};

    const nlohmann::json parsed = nlohmann::json::parse(original.dump());

    EXPECT_EQ(parsed, original);
}
