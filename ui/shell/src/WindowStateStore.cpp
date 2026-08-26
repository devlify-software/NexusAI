#include "nexus/ui/shell/WindowStateStore.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QByteArray>
#include <QGuiApplication>
#include <QMainWindow>
#include <QScreen>
#include <algorithm>

namespace nexus::ui::shell {

WindowStateStore::WindowStateStore(std::shared_ptr<core::config::ConfigurationManager> config)
    : config_(std::move(config)) {}

void WindowStateStore::restore(QMainWindow& window) const {
    window.setMinimumSize(1024, 640);

    const auto geometryB64 = config_->get<std::string>("window.geometry", "");
    const auto stateB64 = config_->get<std::string>("window.state", "");

    bool restoredSuccessfully = false;
    if (!geometryB64.empty()) {
        const auto geometry = QByteArray::fromBase64(QByteArray::fromStdString(geometryB64));
        if (window.restoreGeometry(geometry)) {
            restoredSuccessfully = true;
        }
    }

    if (!restoredSuccessfully) {
        if (auto* primary = QGuiApplication::primaryScreen()) {
            const QRect avail = primary->availableGeometry();
            const int width = std::max(1024, static_cast<int>(avail.width() * 0.8));
            const int height = std::max(640, static_cast<int>(avail.height() * 0.8));
            const int x = avail.x() + (avail.width() - width) / 2;
            const int y = avail.y() + (avail.height() - height) / 2;
            window.setGeometry(x, y, width, height);
        } else {
            window.resize(1280, 800);
        }
    } else {
        // Multi-monitor safety check: Ensure window intersects at least one connected screen
        bool visibleOnScreen = false;
        const QRect windowRect = window.frameGeometry();
        for (QScreen* screen : QGuiApplication::screens()) {
            if (screen->availableGeometry().intersects(windowRect)) {
                visibleOnScreen = true;
                break;
            }
        }
        if (!visibleOnScreen) {
            if (auto* primary = QGuiApplication::primaryScreen()) {
                const QRect avail = primary->availableGeometry();
                window.move(avail.x() + 40, avail.y() + 40);
            }
        }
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
