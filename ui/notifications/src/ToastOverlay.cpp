#include "nexus/ui/notifications/ToastOverlay.hpp"

#include "nexus/core/notifications/NotificationCenter.hpp"

#include <QEvent>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <QVBoxLayout>

namespace nexus::ui::notifications {

using core::notifications::Notification;
using core::notifications::NotificationLevel;

namespace {

QString colorForLevel(NotificationLevel level) {
    switch (level) {
        case NotificationLevel::Info: return "#3a6fd8";
        case NotificationLevel::Success: return "#2e8b52";
        case NotificationLevel::Warning: return "#b9791f";
        case NotificationLevel::Error: return "#c23b31";
        case NotificationLevel::Critical: return "#8e1f1f";
    }
    return "#3a6fd8";
}

constexpr int kToastWidth = 320;
constexpr int kToastSpacing = 8;
constexpr int kAutoDismissMs = 5000;

} // namespace

ToastOverlay::ToastOverlay(std::shared_ptr<core::notifications::NotificationCenter> center,
                           QWidget* parent)
    : QWidget(parent), center_(std::move(center)) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAutoFillBackground(false);

    if (parent != nullptr) {
        parent->installEventFilter(this);
        setGeometry(parent->rect());
    }
    raise();

    connect(center_.get(), &core::notifications::NotificationCenter::notificationPosted, this,
           &ToastOverlay::onNotificationPosted);
}

bool ToastOverlay::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
        repositionToasts();
    }
    return QWidget::eventFilter(watched, event);
}

void ToastOverlay::onNotificationPosted(Notification notification) {
    showToast(notification);
}

void ToastOverlay::showToast(const Notification& notification) {
    auto* toast = new QFrame(this);
    toast->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    toast->setObjectName("toast");
    toast->setFixedWidth(kToastWidth);
    toast->setStyleSheet(QString("QFrame#toast { background-color: %1; border-radius: 8px; }"
                                 "QLabel { color: white; }")
                            .arg(colorForLevel(notification.level)));

    auto* layout = new QVBoxLayout(toast);
    layout->setContentsMargins(12, 8, 12, 8);

    auto* titleLabel = new QLabel(
        QString::fromStdString(notification.title) +
            (notification.count > 1 ? QString(" (×%1)").arg(notification.count) : QString()),
        toast);
    titleLabel->setStyleSheet("font-weight: 600;");

    auto* messageLabel = new QLabel(QString::fromStdString(notification.message), toast);
    messageLabel->setWordWrap(true);

    layout->addWidget(titleLabel);
    layout->addWidget(messageLabel);

    if (notification.action.has_value()) {
        auto* actionButton =
            new QPushButton(QString::fromStdString(notification.action->label), toast);
        actionButton->setStyleSheet("background-color: rgba(255,255,255,40);");
        const auto callback = notification.action->callback;
        connect(actionButton, &QPushButton::clicked, this, [callback]() {
            if (callback) {
                callback();
            }
        });
        layout->addWidget(actionButton);
    }

    toast->show();
    repositionToasts();

    if (!notification.persistent) {
        auto* timer = new QTimer(toast);
        timer->setSingleShot(true);
        timer->setInterval(kAutoDismissMs);
        connect(timer, &QTimer::timeout, toast, [this, toast]() {
            toast->deleteLater();
            // Defer repositioning until after the deleted toast is
            // actually gone from the child list.
            QTimer::singleShot(0, this, &ToastOverlay::repositionToasts);
        });
        timer->start();
    }
}

void ToastOverlay::repositionToasts() {
    int y = 12;
    const auto toasts = findChildren<QFrame*>("toast", Qt::FindDirectChildrenOnly);
    for (auto* toast : toasts) {
        toast->adjustSize();
        toast->move(width() - toast->width() - 12, y);
        y += toast->height() + kToastSpacing;
    }
}

} // namespace nexus::ui::notifications
