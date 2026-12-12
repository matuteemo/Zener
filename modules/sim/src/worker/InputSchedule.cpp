#include "InputSchedule.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <map>

namespace zener::sim_worker {

namespace {

std::string lowercase(std::string text)
{
    std::ranges::transform(text, text.begin(), [](unsigned char letter) { return std::tolower(letter); });
    return text;
}

double finiteNumber(const nlohmann::json& entry, const char* key)
{
    const auto field = entry.find(key);
    if (field == entry.end() || !field->is_number()) {
        throw InvalidSchedule(std::string("every entry needs a numeric '") + key + "'");
    }
    const double number = field->get<double>();
    if (!std::isfinite(number)) {
        throw InvalidSchedule(std::string("'") + key + "' must be finite");
    }
    return number;
}

InputChange parseChange(const nlohmann::json& entry)
{
    if (!entry.is_object()) {
        throw InvalidSchedule("every entry must be an object");
    }
    const auto source = entry.find("source");
    if (source == entry.end() || !source->is_string() || source->get<std::string>().empty()) {
        throw InvalidSchedule("every entry needs a non-empty string 'source'");
    }
    const double time = finiteNumber(entry, "time");
    if (time < 0.0) {
        throw InvalidSchedule("'time' must not be negative");
    }
    return {lowercase(source->get<std::string>()), time, finiteNumber(entry, "value")};
}

nlohmann::json readJson(const std::filesystem::path& path)
{
    std::ifstream stream(path);
    if (!stream) {
        throw InvalidSchedule("cannot read " + path.string());
    }
    try {
        return nlohmann::json::parse(stream);
    } catch (const nlohmann::json::exception& error) {
        throw InvalidSchedule(std::string("not valid JSON: ") + error.what());
    }
}

void requireSpacedChanges(const std::vector<InputChange>& changes)
{
    std::map<std::string, double> lastTime;
    for (const auto& change : changes) {
        const auto previous = lastTime.find(change.source);
        if (previous != lastTime.end() && change.time - previous->second < minimumChangeSpacingSeconds) {
            throw InvalidSchedule("changes of '" + change.source + "' must be at least 20 us apart");
        }
        lastTime[change.source] = change.time;
    }
}

}

InputSchedule InputSchedule::load(const std::filesystem::path& path)
{
    const nlohmann::json document = readJson(path);
    if (!document.is_array()) {
        throw InvalidSchedule("the file must hold an array of changes");
    }
    InputSchedule schedule;
    for (const auto& entry : document) {
        schedule.changes.push_back(parseChange(entry));
    }
    std::ranges::stable_sort(schedule.changes, {}, &InputChange::time);
    requireSpacedChanges(schedule.changes);
    return schedule;
}

std::vector<std::string> InputSchedule::sources() const
{
    std::vector<std::string> names;
    for (const auto& change : changes) {
        if (std::ranges::find(names, change.source) == names.end()) {
            names.push_back(change.source);
        }
    }
    return names;
}

void InputSchedule::publishDue(ExternalSourceRegistry& registry, double time)
{
    while (published < changes.size() && changes[published].time <= time) {
        const InputChange& change = changes[published++];
        registry.publish(change.source, change.time, change.value);
    }
}

}
