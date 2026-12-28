#include <zener/session/FileProjectStore.hpp>

#include <cerrno>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace zener::session {

namespace {

namespace fs = std::filesystem;

constexpr auto schematicName = "schematic.json";
constexpr auto settingsName = "project.json";
constexpr auto lockName = ".lock";
constexpr mode_t readableByAll = 0644;

[[noreturn]] void fail(const fs::path& path)
{
    throw std::system_error(errno, std::generic_category(), path.string());
}

class Descriptor {
public:
    Descriptor(const fs::path& file, int flags)
        : path{file}, number{open(file.c_str(), flags | O_CLOEXEC, readableByAll)}
    {
        if (number < 0) {
            fail(path);
        }
    }

    ~Descriptor() { close(number); }

    Descriptor(const Descriptor&) = delete;
    Descriptor& operator=(const Descriptor&) = delete;

    std::string readAll() const
    {
        std::string text;
        char block[4096];
        for (;;) {
            const auto count = ::read(number, block, sizeof block);
            if (count == 0) {
                return text;
            }
            if (count > 0) {
                text.append(block, static_cast<std::size_t>(count));
            } else if (errno != EINTR) {
                fail(path);
            }
        }
    }

    void writeAll(std::string_view text) const
    {
        while (!text.empty()) {
            const auto count = ::write(number, text.data(), text.size());
            if (count >= 0) {
                text.remove_prefix(static_cast<std::size_t>(count));
            } else if (errno != EINTR) {
                fail(path);
            }
        }
    }

    void flush() const
    {
        if (fsync(number) != 0 && errno != EINVAL) {
            fail(path);
        }
    }

    void takeLock() const
    {
        if (flock(number, LOCK_EX | LOCK_NB) == 0) {
            return;
        }
        if (errno != EWOULDBLOCK) {
            fail(path);
        }
        throw contracts::ProjectLocked("the project " + path.parent_path().string() +
                                       " is open in the process " + readAll());
    }

    void replaceWith(std::string_view text) const
    {
        if (ftruncate(number, 0) != 0) {
            fail(path);
        }
        writeAll(text);
    }

private:
    fs::path path;
    int number;
};

class TemporaryFile {
public:
    TemporaryFile(fs::path file, std::string_view text) : target{std::move(file)}
    {
        const Descriptor descriptor{path(), O_WRONLY | O_CREAT | O_TRUNC};
        try {
            descriptor.writeAll(text);
            descriptor.flush();
        } catch (const std::system_error&) {
            unlink(path().c_str());
            throw;
        }
    }

    ~TemporaryFile()
    {
        if (!isPlaced) {
            unlink(path().c_str());
        }
    }

    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    void place()
    {
        fs::rename(path(), target);
        isPlaced = true;
    }

private:
    fs::path path() const { return target.parent_path() / ("." + target.filename().string() + ".tmp"); }

    fs::path target;
    bool isPlaced{false};
};

std::optional<std::string> readFile(const fs::path& path)
{
    if (!fs::exists(path)) {
        return std::nullopt;
    }
    return Descriptor{path, O_RDONLY}.readAll();
}

void requireNoContent(const fs::path& folder)
{
    for (const auto& entry : fs::directory_iterator{folder}) {
        if (entry.path().filename() != lockName) {
            throw contracts::ProjectExists("the folder " + folder.string() + " is not empty");
        }
    }
}

}

contracts::ProjectLock FileProjectStore::create(const std::string& folder)
{
    fs::create_directory(folder);
    requireNoContent(folder);
    auto taken = lock(folder);
    requireNoContent(folder);
    return taken;
}

contracts::ProjectLock FileProjectStore::lock(const std::string& folder)
{
    const auto file = std::make_shared<Descriptor>(fs::path{folder} / lockName, O_RDWR | O_CREAT);
    file->takeLock();
    file->replaceWith(std::to_string(getpid()));
    return file;
}

contracts::ProjectFiles FileProjectStore::read(const std::string& folder) const
{
    const fs::path path{folder};
    return {.schematic = readFile(path / schematicName), .settings = readFile(path / settingsName)};
}

void FileProjectStore::write(const std::string& folder, const contracts::ProjectFiles& files)
{
    const fs::path path{folder};
    TemporaryFile schematic{path / schematicName, files.schematic.value_or("")};
    TemporaryFile settings{path / settingsName, files.settings.value_or("")};
    schematic.place();
    settings.place();
    Descriptor{path, O_RDONLY | O_DIRECTORY}.flush();
}

}
