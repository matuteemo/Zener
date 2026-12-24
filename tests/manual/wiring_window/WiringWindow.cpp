#include "WiringWindow.hpp"

#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/InvalidCircuit.hpp>
#include <zener/schematic/NetlistCompiler.hpp>
#include <zener/ui/ParameterDialog.hpp>
#include <zener/ui/SchematicCanvas.hpp>

#include <QDockWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QToolBar>

#include <algorithm>
#include <array>
#include <utility>
#include <variant>

WiringWindow::WiringWindow(const zener::contracts::IComponentResolver& componentResolver)
    : resolver(componentResolver)
    , schematic(componentResolver)
    , canvas(new zener::ui::SchematicCanvas(this))
    , netlist(new QPlainTextEdit(this))
{
    setWindowTitle("Zener wiring");
    setCentralWidget(canvas);
    netlist->setReadOnly(true);
    netlist->setFocusPolicy(Qt::ClickFocus);
    auto* panel = new QDockWidget("Netlist", this);
    panel->setWidget(netlist);
    addDockWidget(Qt::RightDockWidgetArea, panel);
    auto* gestures = new QLabel("Click: place, draw a wire or select a component\n"
                                "Click on a pin or a wire, double click or Enter: finish the wire\n"
                                "Ctrl + click: add to the selection or take out\n"
                                "Drag a component: move the selection\n"
                                "Drag from an empty place: select with a box, Ctrl to add\n"
                                "Double click on a component: edit its values\n"
                                "Delete: delete the selection\n"
                                "R: rotate before placing\n"
                                "Wheel: zoom\n"
                                "Middle button: move the view\n"
                                "Esc: cancel or clear the selection",
                                this);
    gestures->setMargin(8);
    gestures->setAlignment(Qt::AlignTop);
    auto* help = new QDockWidget("Mouse and keys", this);
    help->setWidget(gestures);
    addDockWidget(Qt::RightDockWidgetArea, help);
    addToolBarActions();
    connect(canvas, &zener::ui::SchematicCanvas::commandReady, this, &WiringWindow::apply);
    connect(canvas, &zener::ui::SchematicCanvas::editRequested, this, &WiringWindow::edit);
    showCircuit();
}

void WiringWindow::addToolBarActions()
{
    auto* tools = addToolBar("Components");
    for (const auto& [label, libraryId] :
         std::array<std::pair<const char*, const char*>, 5>{{{"DC source", "dc_source"},
                                                             {"Resistor", "resistor"},
                                                             {"Switch", "switch"},
                                                             {"LED", "led"},
                                                             {"Ground", "ground"}}}) {
        tools->addAction(label, this, [this, libraryId] { canvas->startPlacement(libraryId); });
    }
    tools->addSeparator();
    tools->addAction("Start again", this, &WiringWindow::startAgain);
}

void WiringWindow::apply(const zener::contracts::Command& command)
{
    try {
        if (const auto* placement = std::get_if<zener::contracts::PlaceComponent>(&command)) {
            schematic->place(*placement);
        } else if (const auto* wire = std::get_if<zener::contracts::AddWire>(&command)) {
            schematic->add(*wire);
        } else if (const auto* movement = std::get_if<zener::contracts::MoveElements>(&command)) {
            schematic->move(*movement);
        } else if (const auto* detachment = std::get_if<zener::contracts::MoveWireEnd>(&command)) {
            schematic->move(*detachment);
        } else if (const auto* deletion = std::get_if<zener::contracts::DeleteElements>(&command)) {
            schematic->remove(*deletion);
        } else if (const auto* edition = std::get_if<zener::contracts::SetParameters>(&command)) {
            schematic->change(*edition);
        }
        statusBar()->clearMessage();
    } catch (const zener::schematic::InvalidCircuit& error) {
        statusBar()->showMessage(error.what());
    }
    showCircuit();
}

void WiringWindow::edit(const std::string& componentId)
{
    const auto& components = schematic->circuit().components;
    const auto component = std::ranges::find(components, componentId, &zener::contracts::Component::id);
    zener::ui::ParameterDialog dialog(*component, this);
    dialog.exec();
    if (const auto command = dialog.command()) {
        apply(*command);
    }
}

void WiringWindow::startAgain()
{
    schematic.emplace(resolver);
    showCircuit();
}

void WiringWindow::showCircuit()
{
    const auto& circuit = schematic->circuit();
    canvas->setCircuit(circuit, zener::schematic::findNets(circuit));
    try {
        QStringList lines;
        for (const auto& line : zener::schematic::compileNetlist(circuit, resolver)) {
            lines.append(QString::fromStdString(line));
        }
        netlist->setPlainText(lines.join('\n'));
    } catch (const zener::schematic::InvalidCircuit& error) {
        netlist->setPlainText(error.what());
    }
}
