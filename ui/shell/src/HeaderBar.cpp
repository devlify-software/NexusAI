#include "nexus/ui/shell/HeaderBar.hpp"

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QStyle>
#include <QWindow>
#include <QApplication>

namespace nexus::ui::shell {

namespace {

class SearchFieldClickFilter final : public QObject {
public:
    explicit SearchFieldClickFilter(HeaderBar* header) : QObject(header), header_(header) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::MouseButtonPress) {
            emit_activated();
            return true;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    void emit_activated() { emit header_->searchActivated(); }
    HeaderBar* header_;
};

} // namespace

HeaderBar::HeaderBar(QWidget* parent) : QFrame(parent) {
    setObjectName("headerBar");
    setFixedHeight(34);
    setStyleSheet(
        "HeaderBar#headerBar { "
        "background-color: #040914; "
        "border-bottom: 1px solid rgba(255, 255, 255, 0.08); "
        "}"
        "QLabel#headerTitle { "
        "font-family: 'Inter', sans-serif; "
        "font-size: 12px; "
        "font-weight: 600; "
        "color: #94A3B8; "
        "}"
        "QLineEdit#headerSearch { "
        "background-color: rgba(255, 255, 255, 0.05); "
        "border: 1px solid rgba(255, 255, 255, 0.12); "
        "border-radius: 4px; "
        "color: #E2E8F0; "
        "font-size: 11px; "
        "padding: 2px 8px; "
        "}"
        "QLineEdit#headerSearch:hover { "
        "border-color: #00F0FF; "
        "background-color: rgba(0, 240, 255, 0.05); "
        "}"
        "QPushButton.headerActionBtn { "
        "background: transparent; "
        "border: none; "
        "color: #94A3B8; "
        "font-size: 11px; "
        "padding: 2px 8px; "
        "border-radius: 4px; "
        "}"
        "QPushButton.headerActionBtn:hover { "
        "background-color: rgba(255, 255, 255, 0.08); "
        "color: #00F0FF; "
        "}"
        "QPushButton.windowControlBtn { "
        "background: transparent; "
        "border: none; "
        "color: #94A3B8; "
        "font-size: 12px; "
        "min-width: 28px; "
        "max-width: 28px; "
        "min-height: 24px; "
        "max-height: 24px; "
        "border-radius: 2px; "
        "}"
        "QPushButton.windowControlBtn:hover { "
        "background-color: rgba(255, 255, 255, 0.1); "
        "color: #FFFFFF; "
        "}"
        "QPushButton#closeBtn:hover { "
        "background-color: #EF4444; "
        "color: #FFFFFF; "
        "}"
    );

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 2, 8, 2);
    layout->setSpacing(8);

    logoIcon_ = new QLabel(this);
    logoIcon_->setPixmap(style()->standardIcon(QStyle::SP_ComputerIcon).pixmap(16, 16));

    titleLabel_ = new QLabel("Nexus AI", this);
    titleLabel_->setObjectName("headerTitle");

    searchField_ = new QLineEdit(this);
    searchField_->setObjectName("headerSearch");
    searchField_->setPlaceholderText("Search or run command (Ctrl+Shift+P)");
    searchField_->setReadOnly(true);
    searchField_->setFixedWidth(320);
    searchField_->setAccessibleName("Open command palette");
    searchField_->installEventFilter(new SearchFieldClickFilter(this));

    notificationsButton_ = new QPushButton(this);
    notificationsButton_->setIcon(QIcon::fromTheme("preferences-desktop-notification", style()->standardIcon(QStyle::SP_MessageBoxInformation)));
    notificationsButton_->setProperty("class", "headerActionBtn");
    notificationsButton_->setToolTip(tr("Notifications (Ctrl+Shift+N)"));
    notificationsButton_->setAccessibleName("Notifications");

    settingsButton_ = new QPushButton(this);
    settingsButton_->setIcon(QIcon::fromTheme("preferences-system", style()->standardIcon(QStyle::SP_FileDialogDetailedView)));
    settingsButton_->setProperty("class", "headerActionBtn");
    settingsButton_->setToolTip(tr("Settings"));
    settingsButton_->setAccessibleName("Settings");

    profileButton_ = new QPushButton(this);
    profileButton_->setIcon(QIcon::fromTheme("user-identity", style()->standardIcon(QStyle::SP_DialogApplyButton)));
    profileButton_->setProperty("class", "headerActionBtn");
    profileButton_->setToolTip(tr("User Profile"));
    profileButton_->setAccessibleName("Profile");

    minimizeButton_ = new QPushButton("─", this);
    minimizeButton_->setObjectName("minimizeBtn");
    minimizeButton_->setProperty("class", "windowControlBtn");
    minimizeButton_->setToolTip(tr("Minimize"));
    minimizeButton_->setAccessibleName("Minimize");

    maximizeButton_ = new QPushButton("□", this);
    maximizeButton_->setObjectName("maximizeBtn");
    maximizeButton_->setProperty("class", "windowControlBtn");
    maximizeButton_->setToolTip(tr("Maximize / Restore"));
    maximizeButton_->setAccessibleName("Maximize");

    closeButton_ = new QPushButton(this);
    closeButton_->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    closeButton_->setObjectName("closeBtn");
    closeButton_->setProperty("class", "windowControlBtn");
    closeButton_->setToolTip(tr("Close Window"));
    closeButton_->setAccessibleName("Close");

    layout->addWidget(logoIcon_);
    layout->addWidget(titleLabel_);
    layout->addStretch(1);
    layout->addWidget(searchField_);
    layout->addStretch(1);
    layout->addWidget(notificationsButton_);
    layout->addWidget(settingsButton_);
    layout->addWidget(profileButton_);

#ifndef Q_OS_MACOS
    layout->addWidget(minimizeButton_);
    layout->addWidget(maximizeButton_);
    layout->addWidget(closeButton_);
#endif

    connect(notificationsButton_, &QPushButton::clicked, this, &HeaderBar::notificationsRequested);
    connect(settingsButton_, &QPushButton::clicked, this, &HeaderBar::settingsRequested);
    connect(profileButton_, &QPushButton::clicked, this, &HeaderBar::profileRequested);

    connect(minimizeButton_, &QPushButton::clicked, this, [this]() {
        if (window()) window()->showMinimized();
    });
    connect(maximizeButton_, &QPushButton::clicked, this, [this]() {
        if (window()) {
            if (window()->isMaximized()) {
                window()->showNormal();
            } else {
                window()->showMaximized();
            }
        }
    });
    connect(closeButton_, &QPushButton::clicked, this, [this]() {
        if (window()) window()->close();
    });
}

void HeaderBar::setTitle(const QString& title) {
    titleLabel_->setText(title);
}

void HeaderBar::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (window() && window()->windowHandle()) {
            window()->windowHandle()->startSystemMove();
            event->accept();
            return;
        }
    }
    QFrame::mousePressEvent(event);
}

void HeaderBar::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (window()) {
            if (window()->isMaximized()) {
                window()->showNormal();
            } else {
                window()->showMaximized();
            }
            event->accept();
            return;
        }
    }
    QFrame::mouseDoubleClickEvent(event);
}

} // namespace nexus::ui::shell
