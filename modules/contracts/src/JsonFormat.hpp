#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace zener::contracts::format {

using nlohmann::json;

json parse(std::string_view text);
std::string print(const json& document);

void requireArray(const json& source, const std::string& field);
void requireFields(const json& source, const std::string& field, std::initializer_list<const char*> required,
                   std::initializer_list<const char*> optional);

std::int64_t readInteger(const json& source, const std::string& field);
std::int64_t readChoice(const json& source, const std::string& field, std::initializer_list<std::int64_t> choices);
double readNumber(const json& source, const std::string& field);
bool readBoolean(const json& source, const std::string& field);
std::string readString(const json& source, const std::string& field);
std::string readTextChoice(const json& source, const std::string& field, std::initializer_list<const char*> choices);
std::string readUuid(const json& source, const std::string& field);
std::string readType(const json& source, const std::string& field);
std::map<std::string, double> readNumberMap(const json& source, const std::string& field);

template <typename Reader>
auto readList(const json& source, const std::string& field, Reader readItem)
{
    requireArray(source, field);
    std::vector<decltype(readItem(source, field))> items;
    items.reserve(source.size());
    for (const auto& item : source) {
        items.push_back(readItem(item, field));
    }
    return items;
}

template <typename Item, typename Writer>
json writeList(const std::vector<Item>& items, Writer writeItem)
{
    auto list = json::array();
    for (const auto& item : items) {
        list.push_back(writeItem(item));
    }
    return list;
}

}
