#pragma once

#include <QObject>
#include <memory>

QT_BEGIN_NAMESPACE
class QSystemTrayIcon;
class QMenu;
class QAction;
class QMainWindow;
QT_END_NAMESPACE

namespace nexus::core::config {
class ConfigurationManager;
}
namespace nexus::core::notifications {
class NotificationCenter;
struct Notification;
}
namespace nexus::core::diagnostics {
class UpdateManager;
}

namespace nexus::ui::shell {

/// System Tray integration: persistent tray icon, context menu, work offline toggle,
/// notification delivery, and status tooltips across Windows, macOS, and Linux.
class TrayManager final : public QObject {
    Q_OBJECT

public:
    TrayManager(QMainWindow& mainWindow,
                std::shared_ptr<core::config::ConfigurationManager> config,
                std::shared_ptr<core::notifications::NotificationCenter> notifications,
                std::shared_ptr<core::diagnostics::UpdateManager> updateManager,
                QObject* parent = nullptr);
    ~TrayManager() override;

    void setAppQuitting(bool quitting);
    [[nodiscard]] bool isAppQuitting() const;

    void showNotification(const QString& title, const QString& message, bool isError = false);
    void updateStatusTooltip(const QString& statusText);

signals:
    void openMainWindowRequested();
    void workOfflineToggled(bool offline);

private:
    void setupTrayIcon();
    void handleNotificationPosted(const core::notifications::Notification& notification);

    QMainWindow& mainWindow_;
    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::notifications::NotificationCenter> notifications_;
    std::shared_ptr<core::diagnostics::UpdateManager> updateManager_;

    QSystemTrayIcon* trayIcon_ = nullptr;
    QMenu* trayMenu_ = nullptr;
    QAction* statusAction_ = nullptr;
    QAction* workOfflineAction_ = nullptr;

    bool isQuitting_ = false;
};

} // namespace nexus::ui::shell
