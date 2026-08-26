#include "nexus/ui/shell/TrayManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/diagnostics/UpdateManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QMainWindow>
#include <QMenu>
#include <QSystemTrayIcon>

namespace nexus::ui::shell {

TrayManager::TrayManager(QMainWindow& mainWindow,
                         std::shared_ptr<core::config::ConfigurationManager> config,
                         std::shared_ptr<core::notifications::NotificationCenter> notifications,
                         std::shared_ptr<core::diagnostics::UpdateManager> updateManager,
                         QObject* parent)
    : QObject(parent),
      mainWindow_(mainWindow),
      config_(std::move(config)),
      notifications_(std::move(notifications)),
      updateManager_(std::move(updateManager)) {
    setupTrayIcon();

    if (notifications_) {
        connect(notifications_.get(), &core::notifications::NotificationCenter::notificationPosted,
                this, &TrayManager::handleNotificationPosted);
    }

    if (updateManager_) {
        connect(updateManager_.get(), &core::diagnostics::UpdateManager::updateCheckCompleted,
                this, [this](const core::diagnostics::UpdateInfo& info) {
                    const bool notifyUpdates = config_->get<bool>("notifications.notify_updates", true);
                    if (notifyUpdates && info.available) {
                        showNotification(tr("NexusAI Update Available"),
                                         tr("Version %1 is now available for download.").arg(info.latestVersion));
                    }
                });
    }
}

TrayManager::~TrayManager() {
    if (trayIcon_) {
        trayIcon_->hide();
    }
}

void TrayManager::setAppQuitting(bool quitting) {
    isQuitting_ = quitting;
}

bool TrayManager::isAppQuitting() const {
    return isQuitting_;
}

void TrayManager::setupTrayIcon() {
    QIcon appIcon("resources/assets/icons/nexusai.png");
    if (appIcon.isNull()) {
        appIcon = mainWindow_.windowIcon();
    }

    trayMenu_ = new QMenu(&mainWindow_);
    trayMenu_->setStyleSheet(
        "QMenu { background-color: #040914; color: #E2E8F0; border: 1px solid rgba(255,255,255,0.12); padding: 4px; font-family: 'Inter', sans-serif; font-size: 12px; }\n"
        "QMenu::item { padding: 6px 16px; border-radius: 4px; }\n"
        "QMenu::item:selected { background-color: rgba(0, 240, 255, 0.15); color: #00F0FF; }\n"
        "QMenu::separator { height: 1px; background: rgba(255,255,255,0.08); margin: 4px 0px; }"
    );

    statusAction_ = trayMenu_->addAction("NexusAI — Ready");
    statusAction_->setEnabled(false);
    trayMenu_->addSeparator();

    auto* openAction = trayMenu_->addAction(tr("Open NexusAI"));
    connect(openAction, &QAction::triggered, this, [this]() {
        mainWindow_.showNormal();
        mainWindow_.activateWindow();
        mainWindow_.raise();
    });

    const bool isOffline = config_->get<bool>("network.work_offline", false);
    workOfflineAction_ = trayMenu_->addAction(tr("Work Offline"));
    workOfflineAction_->setCheckable(true);
    workOfflineAction_->setChecked(isOffline);
    connect(workOfflineAction_, &QAction::toggled, this, [this](bool checked) {
        config_->set<bool>("network.work_offline", checked);
        config_->save();
        updateStatusTooltip(checked ? "NexusAI — Offline Mode" : "NexusAI — Online");
        emit workOfflineToggled(checked);
    });

    auto* checkUpdateAction = trayMenu_->addAction(tr("Check for Updates"));
    connect(checkUpdateAction, &QAction::triggered, this, [this]() {
        if (updateManager_) {
            const QString feedUrl = QString::fromStdString(config_->get<std::string>(
                "updates.feed_url", "https://api.github.com/repos/your-org/NexusAI/releases/latest"));
            updateManager_->checkForUpdates(feedUrl);
        }
    });

    trayMenu_->addSeparator();

    auto* quitAction = trayMenu_->addAction(tr("Quit NexusAI"));
    connect(quitAction, &QAction::triggered, this, [this]() {
        isQuitting_ = true;
        qApp->quit();
    });

    trayIcon_ = new QSystemTrayIcon(appIcon, this);
    trayIcon_->setContextMenu(trayMenu_);
    trayIcon_->setToolTip(isOffline ? "NexusAI — Offline Mode" : "NexusAI — Online");

    connect(trayIcon_, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            if (mainWindow_.isVisible() && !mainWindow_.isMinimized()) {
                mainWindow_.hide();
            } else {
                mainWindow_.showNormal();
                mainWindow_.activateWindow();
                mainWindow_.raise();
            }
        }
    });

    trayIcon_->show();
}

void TrayManager::updateStatusTooltip(const QString& statusText) {
    if (statusAction_) {
        statusAction_->setText(statusText);
    }
    if (trayIcon_) {
        trayIcon_->setToolTip(statusText);
    }
}

void TrayManager::showNotification(const QString& title, const QString& message, bool isError) {
    if (!trayIcon_ || !QSystemTrayIcon::supportsMessages()) {
        return;
    }
    const auto iconType = isError ? QSystemTrayIcon::Critical : QSystemTrayIcon::Information;
    trayIcon_->showMessage(title, message, iconType, 4000);
}

void TrayManager::handleNotificationPosted(const core::notifications::Notification& notification) {
    const bool notifyTasks = config_->get<bool>("notifications.notify_tasks", true);
    const bool notifyErrors = config_->get<bool>("notifications.notify_errors", true);

    const bool isError = (notification.level == core::notifications::NotificationLevel::Error ||
                          notification.level == core::notifications::NotificationLevel::Critical);

    if (isError && !notifyErrors) return;
    if (!isError && !notifyTasks) return;

    showNotification(QString::fromStdString(notification.title),
                     QString::fromStdString(notification.message),
                     isError);
}

} // namespace nexus::ui::shell
