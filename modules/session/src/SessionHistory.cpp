#include "SessionContent.hpp"

#include <zener/schematic/InvalidCircuit.hpp>

#include <algorithm>
#include <iterator>
#include <utility>

namespace zener::session {

void Session::Content::apply(const contracts::Undo&)
{
    requireInactive();
    const auto* target = history.previous();
    if (target == nullptr) {
        throw Rejection{"nothing_to_undo", "there is no change to undo"};
    }
    auto current = currentState();
    restore(*target);
    history.stepBack(std::move(current));
    publish(Event::CircuitChanged);
}

void Session::Content::apply(const contracts::Redo&)
{
    requireInactive();
    const auto* target = history.next();
    if (target == nullptr) {
        throw Rejection{"nothing_to_redo", "there is no change to redo"};
    }
    auto current = currentState();
    restore(*target);
    history.stepForward(std::move(current));
    publish(Event::CircuitChanged);
}

CircuitState Session::Content::currentState() const
{
    return {.circuit = schematic.circuit(), .closedSwitches = closedSwitches, .movedWipers = movedWipers};
}

void Session::Content::restore(const CircuitState& target)
{
    const auto existing = schematic.circuit().components;
    try {
        schematic.restore(target.circuit);
    } catch (const schematic::InvalidCircuit& error) {
        throw Rejection{"invalid_circuit", error.what()};
    }
    const auto returns = [&](const std::string& id) {
        return std::ranges::find(existing, id, &contracts::Component::id) == existing.end();
    };
    std::ranges::copy_if(target.closedSwitches, std::inserter(closedSwitches, closedSwitches.end()), returns);
    std::ranges::copy_if(target.movedWipers, std::inserter(movedWipers, movedWipers.end()), returns,
                         [](const auto& moved) { return moved.first; });
    forgetDeletedComponents();
}

ProjectView Session::Content::project() const
{
    return {.path = openFolder ? std::optional{openFolder->path} : std::nullopt,
            .modified = saved != SavedState{.circuit = schematic.circuit(), .settings = projectSettings()},
            .canUndo = history.previous() != nullptr,
            .canRedo = history.next() != nullptr};
}

void Session::Content::publishProjectChange()
{
    const auto current = project();
    if (std::exchange(publishedProject, current) != current) {
        publish(Event::ProjectChanged);
    }
}

}
