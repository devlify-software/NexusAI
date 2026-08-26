#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexus::core::plugins {

class IPlugin {
public:
    virtual ~IPlugin() = default;
    [[nodiscard]] virtual std::string name() const = 0;
    [[nodiscard]] virtual std::string version() const = 0;
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
};

struct PluginInfo {
    std::string name;
    std::string version;
    std::string filePath;
    bool loaded = false;
};

class PluginManager final {
public:
    PluginManager() = default;
    ~PluginManager();

    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    bool registerPlugin(std::shared_ptr<IPlugin> plugin);
    bool loadPluginFromFile(const std::string& path);
    void unloadPlugin(const std::string& name);

    [[nodiscard]] std::vector<PluginInfo> listPlugins() const;
    [[nodiscard]] std::shared_ptr<IPlugin> getPlugin(const std::string& name) const;

private:
    std::unordered_map<std::string, std::shared_ptr<IPlugin>> plugins_;
    std::unordered_map<std::string, PluginInfo> info_;
};

} // namespace nexus::core::plugins
