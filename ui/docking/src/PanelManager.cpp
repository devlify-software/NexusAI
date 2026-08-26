#include "nexus/ui/docking/PanelManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QByteArray>
#include <QDockWidget>
#include <QMainWindow>

#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace nexus::ui::docking {

using nlohmann::json;

PanelManager::PanelManager(QMainWindow& host,
                           std::shared_ptr<core::config::ConfigurationManager> config,
                           QObject* parent)
    : QObject(parent), host_(host), config_(std::move(config)) {}

void PanelManager::registerPanel(PanelDescriptor descriptor) {
    if (descriptor.id.empty()) {
        throw std::invalid_argument("Panel id must not be empty");
    }
    if (descriptor.id.find('.') != std::string::npos) {
        throw std::invalid_argument("Panel id '" + descriptor.id + "' must not contain '.'");
    }
    if (!descriptor.factory) {
        throw std::invalid_argument("Panel '" + descriptor.id + "' has no widget factory");
    }
    if (panels_.contains(descriptor.id)) {
        throw std::invalid_argument("Panel already registered: " + descriptor.id);
    }
    // Capture the id in a local before moving descriptor: argument
    // evaluation order for emplace(descriptor.id, {std::move(descriptor)})
    // is unspecified, so reading descriptor.id after the move could read a
    // moved-from (typically empty) string.
    const std::string id = descriptor.id;
    panels_.emplace(id, PanelInstance{std::move(descriptor), nullptr});
}

PanelManager::PanelInstance& PanelManager::requirePanel(const std::string& id) {
    auto it = panels_.find(id);
    if (it == panels_.end()) {
        throw std::out_of_range("No panel registered with id: " + id);
    }
    return it->second;
}

QDockWidget& PanelManager::ensureDockWidget(PanelInstance& instance) {
    if (instance.dockWidget != nullptr) {
        return *instance.dockWidget;
    }

    auto* dock = new QDockWidget(instance.descriptor.title, &host_);
    dock->setObjectName(QString::fromStdString("panel." + instance.descriptor.id));
    dock->setWidget(instance.descriptor.factory());
    dock->setMinimumSize(180, 120);
    dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable |
                      QDockWidget::DockWidgetClosable);

    const std::string capturedId = instance.descriptor.id;
    QObject::connect(dock, &QDockWidget::visibilityChanged, this,
                     [this, capturedId](bool visible) {
                         emit panelVisibilityChanged(QString::fromStdString(capturedId), visible);
                     });

    host_.addDockWidget(instance.descriptor.defaultArea, dock);
    instance.dockWidget = dock;
    return *dock;
}

void PanelManager::showPanel(const std::string& id) {
    auto& instance = requirePanel(id);
    auto& dock = ensureDockWidget(instance);
    dock.show();
    dock.raise();
}

void PanelManager::hidePanel(const std::string& id) {
    auto& instance = requirePanel(id);
    if (instance.dockWidget != nullptr) {
        instance.dockWidget->hide();
    }
}

void PanelManager::togglePanel(const std::string& id) {
    if (isPanelOpen(id)) {
        hidePanel(id);
    } else {
        showPanel(id);
    }
}

bool PanelManager::isPanelOpen(const std::string& id) const {
    auto it = panels_.find(id);
    if (it == panels_.end() || it->second.dockWidget == nullptr) {
        return false;
    }
    return it->second.dockWidget->isVisible();
}

std::vector<std::string> PanelManager::registeredPanelIds() const {
    std::vector<std::string> ids;
    ids.reserve(panels_.size());
    for (const auto& [id, instance] : panels_) {
        ids.push_back(id);
    }
    return ids;
}

void PanelManager::floatPanel(const std::string& id) {
    auto& instance = requirePanel(id);
    auto& dock = ensureDockWidget(instance);
    dock.setFloating(true);
}

void PanelManager::dockPanel(const std::string& id, Qt::DockWidgetArea area) {
    auto& instance = requirePanel(id);
    auto& dock = ensureDockWidget(instance);
    dock.setFloating(false);
    host_.addDockWidget(area, &dock);
}

void PanelManager::tabifyPanels(const std::string& firstId, const std::string& secondId) {
    auto& first = requirePanel(firstId);
    auto& second = requirePanel(secondId);
    if (first.dockWidget == nullptr || second.dockWidget == nullptr) {
        throw std::logic_error("Both panels must be shown before they can be tabified");
    }
    host_.tabifyDockWidget(first.dockWidget, second.dockWidget);
}

void PanelManager::saveLayout(const std::string& name) {
    if (name.find('.') != std::string::npos) {
        throw std::invalid_argument("Layout name '" + name + "' must not contain '.'");
    }
    const auto stateB64 = host_.saveState().toBase64().toStdString();
    config_->set<std::string>("layouts." + name, stateB64);
    config_->save();
}

bool PanelManager::loadLayout(const std::string& name) {
    const auto stateB64 = config_->get<std::string>("layouts." + name, "");
    if (stateB64.empty()) {
        return false;
    }
    const auto state = QByteArray::fromBase64(QByteArray::fromStdString(stateB64));
    return host_.restoreState(state);
}

std::vector<std::string> PanelManager::listLayouts() const {
    std::vector<std::string> names;
    for (const auto& name : config_->keysUnder("layouts")) {
        if (!config_->get<std::string>("layouts." + name, "").empty()) {
            names.push_back(name);
        }
    }
    return names;
}

void PanelManager::deleteLayout(const std::string& name) {
    // ConfigurationManager has no key-removal API (by design — it's meant
    // for structured settings, not arbitrary maps), so "deleting" a layout
    // means overwriting it with an empty value; loadLayout() and
    // listLayouts() both already treat an empty value as "not saved".
    config_->set<std::string>("layouts." + name, std::string());
    config_->save();
}

void PanelManager::exportLayout(const std::string& name, const std::filesystem::path& filePath) const {
    const auto stateB64 = config_->get<std::string>("layouts." + name, "");
    if (stateB64.empty()) {
        throw std::out_of_range("No saved layout named: " + name);
    }

    const json document{
        {"schemaVersion", 1},
        {"name", name},
        {"state", stateB64},
    };

    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw std::runtime_error("Unable to write layout export: " + filePath.string());
    }
    out << document.dump(2);
}

void PanelManager::importLayout(const std::filesystem::path& filePath, const std::string& name) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw std::runtime_error("Unable to read layout file: " + filePath.string());
    }

    json document;
    try {
        in >> document;
    } catch (const json::parse_error& ex) {
        throw std::runtime_error("Malformed layout file " + filePath.string() + ": " + ex.what());
    }

    if (!document.contains("state")) {
        throw std::runtime_error("Layout file missing 'state' field: " + filePath.string());
    }

    config_->set<std::string>("layouts." + name, document.at("state").get<std::string>());
    config_->save();
}

} // namespace nexus::ui::docking
