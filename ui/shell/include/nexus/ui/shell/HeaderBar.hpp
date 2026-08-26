#pragma once

#include <QFrame>

QT_BEGIN_NAMESPACE
class QLabel;
class QLineEdit;
class QPushButton;
class QMouseEvent;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// A slim, modern IDE-style custom title bar (~34px height) with brand title,
/// centered command search bar, quick action icons, and frameless window controls.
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

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QLabel* logoIcon_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    QLineEdit* searchField_ = nullptr;
    QPushButton* notificationsButton_ = nullptr;
    QPushButton* settingsButton_ = nullptr;
    QPushButton* profileButton_ = nullptr;

    QPushButton* minimizeButton_ = nullptr;
    QPushButton* maximizeButton_ = nullptr;
    QPushButton* closeButton_ = nullptr;
};

} // namespace nexus::ui::shell
