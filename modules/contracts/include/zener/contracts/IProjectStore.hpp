#pragma once

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace zener::contracts {

class ProjectLocked : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ProjectExists : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct ProjectFiles {
    std::optional<std::string> schematic{};
    std::optional<std::string> settings{};

    bool operator==(const ProjectFiles&) const = default;
};

using ProjectLock = std::shared_ptr<void>;

class IProjectStore {
public:
    virtual ~IProjectStore() = default;

    [[nodiscard]] virtual ProjectLock create(const std::string& folder) = 0;
    [[nodiscard]] virtual ProjectLock lock(const std::string& folder) = 0;
    virtual ProjectFiles read(const std::string& folder) const = 0;
    virtual void write(const std::string& folder, const ProjectFiles& files) = 0;
};

}
