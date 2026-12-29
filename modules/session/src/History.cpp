#include "History.hpp"

#include <cstddef>
#include <utility>

namespace zener::session {

namespace {

constexpr std::size_t longestHistory = 100;

}

void History::addChange(CircuitState before)
{
    addPrevious(std::move(before));
    redoable.clear();
    lastInstrument.reset();
}

void History::addSettings(CircuitState before, const std::string& instrumentId)
{
    if (lastInstrument == instrumentId) {
        return;
    }
    addChange(std::move(before));
    lastInstrument = instrumentId;
}

void History::removeSettings()
{
    undoable.pop_back();
    lastInstrument.reset();
}

const CircuitState* History::previous() const
{
    return undoable.empty() ? nullptr : &undoable.back();
}

const CircuitState* History::next() const
{
    return redoable.empty() ? nullptr : &redoable.back();
}

void History::stepBack(CircuitState current)
{
    undoable.pop_back();
    redoable.push_back(std::move(current));
    lastInstrument.reset();
}

void History::stepForward(CircuitState current)
{
    redoable.pop_back();
    addPrevious(std::move(current));
    lastInstrument.reset();
}

void History::addPrevious(CircuitState state)
{
    undoable.push_back(std::move(state));
    if (undoable.size() > longestHistory) {
        undoable.pop_front();
    }
}

}
