#pragma once

#include <zener/sim/ipc/ControlProtocol.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace zener::sim_worker {

class LimitWatch {
public:
    using ValueAt = std::function<double(std::size_t)>;

    explicit LimitWatch(std::vector<sim::ipc::Limit> limits = {}) : pending(std::move(limits)) {}

    std::string bind(const std::vector<std::string>& vectors);
    std::vector<sim::ipc::Overload> update(double time, const ValueAt& valueAt);

private:
    struct Watched {
        sim::ipc::Limit limit;
        std::uint32_t id{0};
        std::optional<std::size_t> signal{};
        std::optional<std::size_t> reference{};
        double average{0.0};
        double highest{0.0};
        double highestTime{0.0};
        double reported{0.0};
        double reportTime{0.0};
    };

    std::vector<sim::ipc::Limit> pending;
    std::vector<Watched> watched;
    std::optional<double> previousTime;
};

}
