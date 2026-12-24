#pragma once

#include <zener/session/ISession.hpp>

#include <QString>

#include <string>
#include <string_view>
#include <vector>

namespace zener::ui {

QString formatLimitName(std::string_view name);
QString unitOfQuantity(std::string_view quantity);
QString formatOverload(const session::Overload& overload);
QString formatComponentOverloads(const std::string& componentId, const std::vector<session::Overload>& overloads);

}
