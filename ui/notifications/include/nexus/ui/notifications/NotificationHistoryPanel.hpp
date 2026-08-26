#pragma once

#include <QWidget>

#include <memory>

namespace nexus::core::notifications {
class NotificationCenter;
}
namespace nexus::core::i18n {
class LocalizationManager;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QCheckBox;
QT_END_NAMESPACE

namespace nexus::ui::notifications {

/// Full notification history: search, per-item dismiss, "Dismiss All", and
/// a Silent Mode toggle. Shows every notification ever posted (dismissed
/// or not) — dismissing here only affects the "active" set (and therefore
/// whether it still shows in ToastOverlay/counts as unread), not history.
///
/// Timestamps are formatted via LocalizationManager::currentQLocale(), so
/// they follow the app's current language's date/time conventions rather
/// than one hardcoded format string.
class NotificationHistoryPanel final : public QWidget {
    Q_OBJECT

public:
    NotificationHistoryPanel(std::shared_ptr<core::notifications::NotificationCenter> center,
                            std::shared_ptr<core::i18n::LocalizationManager> localization,
                            QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onSearchChanged(const QString& text);
    void onDismissSelected();
    void onDismissAll();
    void onSilentModeToggled(bool checked);

private:
    std::shared_ptr<core::notifications::NotificationCenter> center_;
    std::shared_ptr<core::i18n::LocalizationManager> localization_;
    QLineEdit* searchBox_ = nullptr;
    QListWidget* listWidget_ = nullptr;
    QCheckBox* silentModeCheckbox_ = nullptr;
};

} // namespace nexus::ui::notifications
