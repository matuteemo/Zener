#pragma once

#include <QIcon>

#include <string_view>

namespace zener::ui {

enum class ToolbarIcon {
    Library,
    Play,
    Pause,
    Stop,
    VoltageProbe,
    CurrentProbe,
    Clear,
    Help,
};

QIcon toolbarIcon(ToolbarIcon kind);
QIcon componentIcon(std::string_view libraryId);

}
