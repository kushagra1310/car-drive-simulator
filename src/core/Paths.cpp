#include "core/Paths.h"

#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace
{
fs::path executableDir()
{
    std::error_code ec;
    fs::path exe = fs::read_symlink("/proc/self/exe", ec); // Linux
    return ec ? fs::path() : exe.parent_path();
}

const fs::path &assetRoot()
{
    static const fs::path root = [] {
        std::error_code ec;
        for (const fs::path &base : {executableDir(), fs::current_path(ec)})
        {
            if (base.empty())
                continue;
            fs::path candidate = base / "assets";
            if (fs::is_directory(candidate, ec))
                return candidate;
        }
        return fs::path("assets"); // let the caller report the missing file
    }();
    return root;
}
} // namespace

std::string assetPath(const std::string &relative)
{
    return (assetRoot() / relative).string();
}
