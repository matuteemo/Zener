#pragma once

#include <zener/session/ISession.hpp>

#include <QColor>
#include <QString>

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace zener::ui {

struct SignalChoice {
    using Pin = std::pair<std::string, std::size_t>;

    QString label;
    QString unit;
    session::Signal signal;
    std::vector<Pin> pins{};
    std::optional<QColor> color{};
};

std::vector<SignalChoice> signalChoices(const session::ISession& session);
std::optional<std::size_t> findSameSignal(const SignalChoice& chosen, const std::vector<SignalChoice>& choices);

}
