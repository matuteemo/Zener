#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace zener::sim_worker {

inline constexpr double rampSeconds = 10e-6;

struct Ramp {
    double start{0.0};
    double from{0.0};
    double to{0.0};

    double valueAt(double time) const
    {
        if (time <= start) {
            return from;
        }
        if (time >= start + rampSeconds) {
            return to;
        }
        return from + (to - from) * (time - start) / rampSeconds;
    }

    bool changesAfter(double time) const { return from != to && time < start + rampSeconds; }
};

class ExternalSourceRegistry {
public:
    explicit ExternalSourceRegistry(std::vector<std::string> sourceNames)
        : names(std::move(sourceNames)), slots(names.size())
    {
    }

    void publish(std::string_view source, double start, double target)
    {
        Slot* slot = find(source);
        if (slot == nullptr) {
            return;
        }
        const Ramp current{slot->start.load(), slot->from.load(), slot->to.load()};
        const double from = start <= 0.0 ? target : current.valueAt(start);
        const std::uint32_t sequence = slot->sequence.load();
        slot->sequence.store(sequence + 1);
        slot->start.store(start);
        slot->from.store(from);
        slot->to.store(target);
        slot->sequence.store(sequence + 2);
    }

    double valueAt(std::string_view source, double time)
    {
        Slot* slot = find(source);
        if (slot == nullptr) {
            return 0.0;
        }
        slot->read.store(true, std::memory_order_relaxed);
        return consistentRamp(*slot).valueAt(time);
    }

    Ramp snapshot(std::string_view source) const
    {
        const Slot* slot = find(source);
        return slot == nullptr ? Ramp{} : consistentRamp(*slot);
    }

    bool requested(std::string_view source) const
    {
        const Slot* slot = find(source);
        return slot != nullptr && slot->read.load(std::memory_order_relaxed);
    }

private:
    struct Slot {
        std::atomic<std::uint32_t> sequence{0};
        std::atomic<double> start{0.0};
        std::atomic<double> from{0.0};
        std::atomic<double> to{0.0};
        std::atomic<bool> read{false};
    };

    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    static_assert(std::atomic<double>::is_always_lock_free);
    static_assert(std::atomic<bool>::is_always_lock_free);

    static Ramp consistentRamp(const Slot& slot)
    {
        for (;;) {
            const std::uint32_t before = slot.sequence.load();
            if (before % 2 == 0) {
                const Ramp ramp{slot.start.load(), slot.from.load(), slot.to.load()};
                if (slot.sequence.load() == before) {
                    return ramp;
                }
            }
        }
    }

    std::size_t indexOf(std::string_view source) const
    {
        std::size_t index = 0;
        while (index < names.size() && names[index] != source) {
            ++index;
        }
        return index;
    }

    Slot* find(std::string_view source)
    {
        const std::size_t index = indexOf(source);
        return index < slots.size() ? &slots[index] : nullptr;
    }

    const Slot* find(std::string_view source) const
    {
        const std::size_t index = indexOf(source);
        return index < slots.size() ? &slots[index] : nullptr;
    }

    std::vector<std::string> names;
    std::vector<Slot> slots;
};

}
