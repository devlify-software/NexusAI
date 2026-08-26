#include "nexus/ui/shell/HeaderBar.hpp"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>

namespace nexus::ui::shell {

namespace {

/// Makes a QLineEdit behave as a button that opens the command palette
/// rather than an editable field — real typing happens in the palette
/// dialog itself, so this only needs to detect a click.
class SearchFieldClickFilter final : public QObject {
public:
    explicit SearchFieldClickFilter(HeaderBar* header) : QObject(header), header_(header) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::MouseButtonPress) {
            emit_activated();
            return true; // swallow the click; the field never gains a caret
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
    setFixedHeight(52);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 8, 16, 8);
    layout->setSpacing(12);

    titleLabel_ = new QLabel("Nexus AI", this);
    titleLabel_->setObjectName("headerTitle");

    searchField_ = new QLineEdit(this);
    searchField_->setPlaceholderText("Search or run a command (Ctrl+Shift+P)…");
    searchField_->setReadOnly(true);
    searchField_->setFixedWidth(360);
    searchField_->setAccessibleName("Open command palette");
    searchField_->setAccessibleDescription(
        "Opens the command palette to search commands and settings");
    searchField_->installEventFilter(new SearchFieldClickFilter(this));

    notificationsButton_ = new QPushButton("Notifications", this);
    settingsButton_ = new QPushButton("Settings", this);
    profileButton_ = new QPushButton("Profile", this);
    notificationsButton_->setAccessibleName("Notifications");
    settingsButton_->setAccessibleName("Settings");
    profileButton_->setAccessibleName("Profile");

    layout->addWidget(titleLabel_);
    layout->addStretch(1);
    layout->addWidget(searchField_);
    layout->addStretch(1);
    layout->addWidget(notificationsButton_);
    layout->addWidget(settingsButton_);
    layout->addWidget(profileButton_);

    connect(notificationsButton_, &QPushButton::clicked, this,
           &HeaderBar::notificationsRequested);
    connect(settingsButton_, &QPushButton::clicked, this, &HeaderBar::settingsRequested);
    connect(profileButton_, &QPushButton::clicked, this, &HeaderBar::profileRequested);
}

void HeaderBar::setTitle(const QString& title) {
    titleLabel_->setText(title);
}

} // namespace nexus::ui::shell
