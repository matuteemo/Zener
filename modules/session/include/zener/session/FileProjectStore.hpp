#pragma once

#include <zener/contracts/IProjectStore.hpp>

#include <string>

namespace zener::session {

class FileProjectStore final : public contracts::IProjectStore {
public:
    [[nodiscard]] contracts::ProjectLock create(const std::string& folder) override;
    [[nodiscard]] contracts::ProjectLock lock(const std::string& folder) override;
    contracts::ProjectFiles read(const std::string& folder) const override;
    void write(const std::string& folder, const contracts::ProjectFiles& files) override;
};

}
