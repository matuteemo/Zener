#include "SampleFormats.hpp"

#include <nlohmann/json-schema.hpp>
#include <nlohmann/json.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

namespace samples = zener::contracts::samples;

using nlohmann::json;
using nlohmann::json_schema::json_validator;
using zener::contracts::toJson;

json readSchema(const std::string& file)
{
    std::ifstream stream{std::filesystem::path{ZENER_SCHEMAS_DIR} / file};
    return json::parse(stream);
}

void ignoreFormat(const std::string&, const std::string&) {}

void validateSchema(const json& schema)
{
    const json_validator validator{nlohmann::json_schema::draft7_schema_builtin, nullptr, ignoreFormat};
    validator.validate(schema);
}

void validateDocument(const json& schema, const json& document)
{
    const json_validator validator{schema, nullptr, nlohmann::json_schema::default_string_format_check};
    validator.validate(document);
}

void expectConforms(const std::string& schemaFile, const std::string& text)
{
    const auto schema = readSchema(schemaFile);

    EXPECT_NO_THROW(validateSchema(schema));
    EXPECT_NO_THROW(validateDocument(schema, json::parse(text)));
}

class ContractsCommandConformanceTests : public ::testing::TestWithParam<samples::NamedCommand> {};

TEST_P(ContractsCommandConformanceTests, SerializedCommandConformsToItsSchema)
{
    const auto text = toJson(GetParam().command);

    expectConforms("commands.json", text);
}

INSTANTIATE_TEST_SUITE_P(EveryCommand, ContractsCommandConformanceTests,
                         ::testing::ValuesIn(samples::everyCommand()));

TEST(ContractsConformanceTests, SerializedCircuitConformsToItsSchema)
{
    const auto text = toJson(samples::circuit());

    expectConforms("circuit.json", text);
}

TEST(ContractsConformanceTests, SerializedCircuitWithInstrumentsConformsToItsSchema)
{
    const auto text = toJson(samples::circuitWithInstruments());

    expectConforms("circuit.json", text);
}

TEST(ContractsConformanceTests, SerializedCommandWithAntiAliasConformsToItsSchema)
{
    const auto text = toJson(samples::configureWithAntiAlias());

    expectConforms("commands.json", text);
}

TEST(ContractsConformanceTests, SerializedCircuitWithAntiAliasConformsToItsSchema)
{
    const auto text = toJson(samples::circuitWithAntiAlias());

    expectConforms("circuit.json", text);
}

TEST(ContractsConformanceTests, SerializedCircuitWithProbesConformsToItsSchema)
{
    const auto text = toJson(samples::circuitWithProbes());

    expectConforms("circuit.json", text);
}

TEST(ContractsConformanceTests, SerializedPlainDescriptorConformsToItsSchema)
{
    const auto text = toJson(samples::plainDescriptor());

    expectConforms("component.json", text);
}

TEST(ContractsConformanceTests, SerializedDescriptorWithEveryFieldConformsToItsSchema)
{
    const auto text = toJson(samples::descriptorWithEveryField());

    expectConforms("component.json", text);
}

TEST(ContractsConformanceTests, SerializedDescriptorWithARealPartConformsToItsSchema)
{
    const auto text = toJson(samples::descriptorWithARealPart());

    expectConforms("component.json", text);
}

}
