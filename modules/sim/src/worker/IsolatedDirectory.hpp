#pragma once

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace zener::sim_worker {

class IsolatedDirectory {
public:
    IsolatedDirectory()
    {
        std::string pattern = (std::filesystem::temp_directory_path() / "zener-spice-worker-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::system_error(errno, std::generic_category(), "cannot create an isolated directory");
        }
        path = pattern;
        try {
            std::filesystem::current_path(path);
            writeInitFile();
        } catch (...) {
            remove();
            throw;
        }
    }

    IsolatedDirectory(const IsolatedDirectory&) = delete;
    IsolatedDirectory& operator=(const IsolatedDirectory&) = delete;

    ~IsolatedDirectory() { remove(); }

private:
    static void writeInitFile()
    {
        std::ofstream stream(".spiceinit");
        stream << "*\n" << std::flush;
        if (!stream) {
            throw std::system_error(errno, std::generic_category(), "cannot isolate the ngspice initialization");
        }
    }

    void remove() const
    {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
    }

    std::filesystem::path path;
};

}
