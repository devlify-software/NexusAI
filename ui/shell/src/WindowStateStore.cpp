#include "nexus/ui/shell/WindowStateStore.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QByteArray>
#include <QMainWindow>

namespace nexus::ui::shell {

WindowStateStore::WindowStateStore(std::shared_ptr<core::config::ConfigurationManager> config)
    : config_(std::move(config)) {}

void WindowStateStore::restore(QMainWindow& window) const {
    const auto geometryB64 = config_->get<std::string>("window.geometry", "");
    const auto stateB64 = config_->get<std::string>("window.state", "");

    if (!geometryB64.empty()) {
        const auto geometry = QByteArray::fromBase64(QByteArray::fromStdString(geometryB64));
        window.restoreGeometry(geometry);
    }
    if (!stateB64.empty()) {
        const auto state = QByteArray::fromBase64(QByteArray::fromStdString(stateB64));
        window.restoreState(state);
    }
}

void WindowStateStore::save(const QMainWindow& window) const {
    const auto geometry = window.saveGeometry().toBase64().toStdString();
    const auto state = window.saveState().toBase64().toStdString();

    config_->set<std::string>("window.geometry", geometry);
    config_->set<std::string>("window.state", state);
    config_->save();
}

} // namespace nexus::ui::shell
