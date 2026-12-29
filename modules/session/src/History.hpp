#pragma once

#include <zener/contracts/Formats.hpp>

#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace zener::session {

struct CircuitState {
    contracts::Circuit circuit{};
    std::set<std::string> closedSwitches{};
    std::map<std::string, double> movedWipers{};
};

class History {
public:
    void addChange(CircuitState before);
    void addSettings(CircuitState before, const std::string& instrumentId);
    void removeSettings();

    const CircuitState* previous() const;
    const CircuitState* next() const;
    void stepBack(CircuitState current);
    void stepForward(CircuitState current);

private:
    void addPrevious(CircuitState state);

    std::deque<CircuitState> undoable{};
    std::vector<CircuitState> redoable{};
    std::optional<std::string> lastInstrument{};
};

}
