#include "nexus/core/plugins/PluginManager.hpp"

namespace nexus::core::plugins {

PluginManager::~PluginManager() {
    for (auto& [name, plugin] : plugins_) {
        if (plugin) {
            plugin->shutdown();
        }
    }
    plugins_.clear();
}

bool PluginManager::registerPlugin(std::shared_ptr<IPlugin> plugin) {
    if (!plugin) return false;
    const std::string pluginName = plugin->name();
    if (plugins_.find(pluginName) != plugins_.end()) {
        return false; // Already registered
    }

    if (!plugin->initialize()) {
        return false;
    }

    plugins_[pluginName] = plugin;
    PluginInfo info;
    info.name = pluginName;
    info.version = plugin->version();
    info.filePath = "in-memory";
    info.loaded = true;
    info_[pluginName] = info;
    return true;
}

bool PluginManager::loadPluginFromFile(const std::string& path) {
    // Dynamic loading placeholder for .so/.dll plugin files
    (void)path;
    return false;
}

void PluginManager::unloadPlugin(const std::string& name) {
    auto it = plugins_.find(name);
    if (it != plugins_.end()) {
        if (it->second) {
            it->second->shutdown();
        }
        plugins_.erase(it);
        info_.erase(name);
    }
}

std::vector<PluginInfo> PluginManager::listPlugins() const {
    std::vector<PluginInfo> list;
    list.reserve(info_.size());
    for (const auto& [_, info] : info_) {
        list.push_back(info);
    }
    return list;
}

std::shared_ptr<IPlugin> PluginManager::getPlugin(const std::string& name) const {
    auto it = plugins_.find(name);
    if (it != plugins_.end()) {
        return it->second;
    }
    return nullptr;
}

} // namespace nexus::core::plugins
