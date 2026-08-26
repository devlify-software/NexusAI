#include "nexus/core/filesystem/WorkspaceScanner.hpp"

#include <algorithm>

namespace nexus::core::filesystem {

WorkspaceScanner::WorkspaceScanner(std::string rootPath)
    : rootPath_(std::move(rootPath)) {}

void WorkspaceScanner::setRootPath(const std::string& rootPath) {
    rootPath_ = rootPath;
}

std::vector<FileItemInfo> WorkspaceScanner::scanDirectory(const std::string& path) const {
    std::vector<FileItemInfo> items;
    std::string target = path.empty() ? rootPath_ : path;

    if (!std::filesystem::exists(target)) return items;

    for (const auto& entry : std::filesystem::directory_iterator(target)) {
        FileItemInfo info;
        info.name = entry.path().filename().string();
        info.path = entry.path().string();
        info.isDirectory = entry.is_directory();
        if (!info.isDirectory && entry.is_regular_file()) {
            info.sizeBytes = entry.file_size();
        }
        items.push_back(info);
    }
    return items;
}

std::vector<FileItemInfo> WorkspaceScanner::searchFiles(const std::string& query) const {
    std::vector<FileItemInfo> results;
    if (query.empty() || !std::filesystem::exists(rootPath_)) return results;

    std::string lowerQuery = query;
    std::transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(), ::tolower);

    for (const auto& entry : std::filesystem::recursive_directory_iterator(rootPath_)) {
        std::string filename = entry.path().filename().string();
        std::string lowerFilename = filename;
        std::transform(lowerFilename.begin(), lowerFilename.end(), lowerFilename.begin(), ::tolower);

        if (lowerFilename.find(lowerQuery) != std::string::npos) {
            FileItemInfo info;
            info.name = filename;
            info.path = entry.path().string();
            info.isDirectory = entry.is_directory();
            if (!info.isDirectory && entry.is_regular_file()) {
                info.sizeBytes = entry.file_size();
            }
            results.push_back(info);
        }
    }
    return results;
}

} // namespace nexus::core::filesystem
