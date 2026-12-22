#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>
#include <zener/schematic/Schematic.hpp>

#include <QMainWindow>

#include <optional>
#include <string>

class QPlainTextEdit;

namespace zener::ui {
class SchematicCanvas;
}

class WiringWindow : public QMainWindow {
public:
    explicit WiringWindow(const zener::contracts::IComponentResolver& componentResolver);

private:
    void addToolBarActions();
    void apply(const zener::contracts::Command& command);
    void edit(const std::string& componentId);
    void startAgain();
    void showCircuit();

    const zener::contracts::IComponentResolver& resolver;
    std::optional<zener::schematic::Schematic> schematic;
    zener::ui::SchematicCanvas* canvas;
    QPlainTextEdit* netlist;
};
