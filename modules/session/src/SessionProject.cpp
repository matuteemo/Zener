#include "SessionContent.hpp"

#include <zener/contracts/InvalidFormat.hpp>
#include <zener/schematic/InvalidCircuit.hpp>

#include <filesystem>
#include <system_error>
#include <utility>

namespace zener::session {

namespace {

constexpr auto pushButton = "push_button";

template <typename Access>
auto access(const std::string& failureCode, const Access& operation)
{
    try {
        return operation();
    } catch (const contracts::ProjectLocked& error) {
        throw Rejection{"project_locked", error.what()};
    } catch (const contracts::ProjectExists& error) {
        throw Rejection{"project_exists", error.what()};
    } catch (const std::system_error& error) {
        throw Rejection{failureCode, error.what()};
    }
}

std::string folderAt(const std::string& path)
{
    const auto folder = std::filesystem::weakly_canonical(std::filesystem::absolute(path));
    return (folder.has_filename() ? folder : folder.parent_path()).string();
}

contracts::ProjectFiles requireFiles(contracts::ProjectFiles files, const std::string& folder)
{
    if (!files.schematic || !files.settings) {
        throw Rejection{"project_unreadable", "the folder " + folder + " has no " +
                                                  (files.schematic ? "project.json" : "schematic.json")};
    }
    return files;
}

template <typename Read>
auto parse(const std::string& file, const Read& read)
{
    try {
        return read();
    } catch (const contracts::InvalidFormat& error) {
        throw Rejection{"invalid_project", file + ": " + error.what()};
    }
}

bool isChanged(const std::optional<std::string>& found, const std::optional<std::string>& known)
{
    return found && found != known;
}

}

void Session::Content::apply(const contracts::NewProject&)
{
    requireInactive();
    replaceProject({}, {}, std::nullopt);
}

void Session::Content::apply(const contracts::OpenProject& command)
{
    requireInactive();
    const auto unreadable = "project_unreadable";
    const auto folder = access(unreadable, [&] { return folderAt(command.path); });
    const auto readFiles = [&] {
        return requireFiles(access(unreadable, [&] { return store.read(folder); }), folder);
    };
    readFiles();
    const bool isOwn = openFolder && openFolder->path == folder;
    auto lock = isOwn ? openFolder->lock : access(unreadable, [&] { return store.lock(folder); });
    auto files = readFiles();
    const auto circuit = parse("schematic.json", [&] { return contracts::readCircuit(*files.schematic); });
    const auto settings = parse("project.json", [&] { return contracts::readProjectSettings(*files.settings); });
    replaceProject(circuit, settings,
                   OpenFolder{.path = folder, .lock = std::move(lock), .files = std::move(files)});
}

void Session::Content::apply(const contracts::SaveProject& command)
{
    if (!command.path && !openFolder) {
        throw Rejection{"no_project_path", "the project has no folder yet"};
    }
    const auto unwritable = "project_unwritable";
    const auto folder =
        command.path ? access(unwritable, [&] { return folderAt(*command.path); }) : openFolder->path;
    const bool isOwn = openFolder && openFolder->path == folder;
    if (isOwn && !command.replace_outside_changes.value_or(false)) {
        requireNoOutsideChanges();
    }
    auto lock = isOwn ? openFolder->lock : access(unwritable, [&] { return store.create(folder); });
    const auto settings = projectSettings();
    contracts::ProjectFiles files{.schematic = contracts::toJson(schematic.circuit()),
                                  .settings = contracts::toJson(settings)};
    access(unwritable, [&] { store.write(folder, files); });
    openFolder = OpenFolder{.path = folder, .lock = std::move(lock), .files = std::move(files)};
    saved = {.circuit = schematic.circuit(), .settings = settings};
}

void Session::Content::takeAsInitialState()
{
    history = {};
    saved = {.circuit = schematic.circuit(), .settings = projectSettings()};
}

void Session::Content::requireNoOutsideChanges() const
{
    const auto found = access("project_unwritable", [&] { return store.read(openFolder->path); });
    if (isChanged(found.schematic, openFolder->files.schematic) ||
        isChanged(found.settings, openFolder->files.settings)) {
        throw Rejection{"project_changed_outside",
                        "another program changed the files of the project " + openFolder->path};
    }
}

contracts::ProjectSettings Session::Content::projectSettings() const
{
    contracts::ProjectSettings settings{.format_version = 1, .wiper_positions = movedWipers};
    for (const auto& id : closedSwitches) {
        if (findComponent(id)->library_id != pushButton) {
            settings.closed_switches.push_back(id);
        }
    }
    return settings;
}

void Session::Content::load(const contracts::Circuit& circuit, const contracts::ProjectSettings& settings)
{
    auto withoutInstruments = circuit;
    for (auto& component : withoutInstruments.components) {
        component.oscilloscope.reset();
        component.multimeter.reset();
    }
    schematic.restore(withoutInstruments);
    for (const auto& component : circuit.components) {
        if (component.oscilloscope) {
            apply(contracts::ConfigureOscilloscope{.component_id = component.id, .settings = *component.oscilloscope});
        }
        if (component.multimeter) {
            apply(contracts::ConfigureMultimeter{.component_id = component.id, .settings = *component.multimeter});
        }
    }
    for (const auto& id : settings.closed_switches) {
        if (findComponent(id) != nullptr) {
            apply(contracts::SetSwitch{.component_id = id, .closed = true});
        }
    }
    for (const auto& [id, position] : settings.wiper_positions) {
        if (findComponent(id) != nullptr) {
            apply(contracts::SetWiper{.component_id = id, .position = position});
        }
    }
    schematic.restore(circuit);
}

void Session::Content::replaceProject(const contracts::Circuit& circuit, const contracts::ProjectSettings& settings,
                                      std::optional<OpenFolder> folder)
{
    Content loaded{resolver, simulator, store};
    try {
        loaded.load(circuit, settings);
        schematic.restore(circuit);
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{"invalid_project", error.what()};
    } catch (const Rejection& rejection) {
        throw Rejection{"invalid_project", rejection.message};
    }
    closedSwitches = std::move(loaded.closedSwitches);
    movedWipers = std::move(loaded.movedWipers);
    openFolder = std::move(folder);
    bench.stop();
    takeAsInitialState();
    publish(Event::CircuitChanged);
    if (!std::exchange(excesses, {}).empty()) {
        publish(Event::OverloadsChanged);
    }
}

}
