#pragma once

#include "InstrumentFixture.hpp"

#include <gtest/gtest.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <system_error>

namespace zener::session::samples {

inline constexpr int potentiometer = added;
inline constexpr int firstWire = 21;
inline constexpr int secondWire = 22;
inline constexpr int ratedResistor = 23;

class TemporaryFolder {
public:
    TemporaryFolder()
    {
        auto pattern = (std::filesystem::temp_directory_path() / "zener-project-test-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::system_error(errno, std::generic_category(), "cannot create a temporary folder");
        }
        path = std::filesystem::canonical(pattern);
    }

    ~TemporaryFolder() { std::filesystem::remove_all(path); }

    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    std::filesystem::path path;
};

inline std::string textOf(const std::filesystem::path& file)
{
    std::ifstream stream{file};
    return {std::istreambuf_iterator<char>{stream}, {}};
}

inline void writeText(const std::filesystem::path& file, const std::string& text)
{
    std::ofstream{file} << text;
}

inline contracts::SetParameters setResistance(double value)
{
    return {.component_id = uuid(resistor), .parameters = {{"resistance", value}}};
}

inline contracts::SetWiper moveWiper(double position)
{
    return {.component_id = uuid(potentiometer), .position = position};
}

class ProjectTests : public InstrumentSessionTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(InstrumentSessionTests::SetUp());
        ASSERT_TRUE(accepts(place(potentiometer, "RV1", "potentiometer", at(0, 20))));
        ASSERT_TRUE(accepts(contracts::AddWire{.id = uuid(firstWire), .points = {at(-2, 20), at(-2, 18), at(0, 18)}}));
        ASSERT_TRUE(accepts(contracts::AddWire{.id = uuid(secondWire), .points = {at(2, 20), at(2, 18), at(0, 18)}}));
        ASSERT_TRUE(accepts(moveWiper(0.25)));
        ASSERT_TRUE(accepts(setSwitch(true)));
        ASSERT_TRUE(configure([](auto& settings) { settings.channel_1.volts_per_division = 0.5; }).ok());
    }

    CommandResult save(const std::filesystem::path& path)
    {
        return session->execute(contracts::SaveProject{.path = path.string()});
    }

    std::string codeOf(const contracts::Command& command) { return session->execute(command).code; }

    std::unique_ptr<Session> anotherSession() { return std::make_unique<Session>(resolver, otherSimulator, store); }

    static std::string codeOfOpening(Session& other, const std::filesystem::path& path)
    {
        return other.execute(contracts::OpenProject{.path = path.string()}).code;
    }

    TemporaryFolder temporary;
    std::filesystem::path folder{temporary.path / "filter"};
    std::filesystem::path otherFolder{temporary.path / "other"};
    std::filesystem::path schematicFile{folder / "schematic.json"};
    std::filesystem::path settingsFile{folder / "project.json"};
    FakeSimulator otherSimulator;
};

class SavedProjectTests : public ProjectTests {
protected:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(ProjectTests::SetUp());
        const auto result = save(folder);
        ASSERT_TRUE(result.ok()) << result.code << ": " << result.message;
    }
};

}
