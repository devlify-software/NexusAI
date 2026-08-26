#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace nexus::core::filesystem {

struct FileItemInfo {
    std::string name;
    std::string path;
    uint64_t sizeBytes = 0;
    bool isDirectory = false;
};

class WorkspaceScanner final {
public:
    explicit WorkspaceScanner(std::string rootPath = ".");
    ~WorkspaceScanner() = default;

    [[nodiscard]] std::vector<FileItemInfo> scanDirectory(const std::string& path = "") const;
    [[nodiscard]] std::vector<FileItemInfo> searchFiles(const std::string& query) const;

    void setRootPath(const std::string& rootPath);
    [[nodiscard]] std::string rootPath() const { return rootPath_; }

private:
    std::string rootPath_;
};

} // namespace nexus::core::filesystem
