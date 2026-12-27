#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/contracts/IComponentResolver.hpp>

namespace zener::schematic {

class Schematic {
public:
    explicit Schematic(const contracts::IComponentResolver& componentResolver);

    void place(const contracts::PlaceComponent& placement);
    void place(const contracts::PlaceProbe& placement);
    void add(const contracts::AddWire& addition);
    void move(const contracts::MoveElements& movement);
    void move(const contracts::MoveWireEnd& movement);
    void move(const contracts::MoveProbe& movement);
    void remove(const contracts::DeleteElements& deletion);
    void change(const contracts::SetParameters& edition);
    void change(const contracts::SetProbeLabel& edition);
    void configure(const contracts::ConfigureOscilloscope& configuration);
    void configure(const contracts::ConfigureMultimeter& configuration);
    void restore(const contracts::Circuit& saved);

    const contracts::Circuit& circuit() const;

private:
    const contracts::IComponentResolver& resolver;
    contracts::Circuit content;
};

}
