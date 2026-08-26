#pragma once

#include <QFrame>

QT_BEGIN_NAMESPACE
class QLabel;
class QLineEdit;
class QPushButton;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Top application bar: brand/title, a search field that opens the command
/// palette, and settings/notifications buttons.
///
/// Custom window controls (minimize/maximize/close) are intentionally *not*
/// implemented here — that requires a frameless window with platform-
/// specific hit-testing for resize/drag, which is out of scope for this
/// slice. The native OS title bar is used instead.
class HeaderBar final : public QFrame {
    Q_OBJECT

public:
    explicit HeaderBar(QWidget* parent = nullptr);

    void setTitle(const QString& title);

signals:
    void searchActivated();
    void settingsRequested();
    void notificationsRequested();
    void profileRequested();

private:
    QLabel* titleLabel_ = nullptr;
    QLineEdit* searchField_ = nullptr;
    QPushButton* notificationsButton_ = nullptr;
    QPushButton* settingsButton_ = nullptr;
    QPushButton* profileButton_ = nullptr;
};

} // namespace nexus::ui::shell
