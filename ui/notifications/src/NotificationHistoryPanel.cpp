#include "nexus/ui/notifications/NotificationHistoryPanel.hpp"

#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"
#include "nexus/ui/widgets/BadgeWidget.hpp"

#include <QCheckBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace nexus::ui::notifications {

using core::notifications::Notification;
using core::notifications::NotificationCenter;
using core::notifications::NotificationLevel;
using ui::widgets::BadgeWidget;

namespace {

QString levelLabel(NotificationLevel level) {
    switch (level) {
        case NotificationLevel::Info: return "Info";
        case NotificationLevel::Success: return "Success";
        case NotificationLevel::Warning: return "Warning";
        case NotificationLevel::Error: return "Error";
        case NotificationLevel::Critical: return "Critical";
    }
    return "Info";
}

BadgeWidget::Variant badgeVariantForLevel(NotificationLevel level) {
    switch (level) {
        case NotificationLevel::Info: return BadgeWidget::Variant::Info;
        case NotificationLevel::Success: return BadgeWidget::Variant::Success;
        case NotificationLevel::Warning: return BadgeWidget::Variant::Warning;
        case NotificationLevel::Error: return BadgeWidget::Variant::Error;
        case NotificationLevel::Critical: return BadgeWidget::Variant::Critical;
    }
    return BadgeWidget::Variant::Info;
}

QWidget* buildNotificationRow(const Notification& notification, const QLocale& locale) {
    auto* row = new QWidget();
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(6, 4, 6, 4);

    auto* badge = new BadgeWidget(levelLabel(notification.level),
                                 badgeVariantForLevel(notification.level), row);

    auto* textColumn = new QWidget(row);
    auto* textLayout = new QVBoxLayout(textColumn);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(1);

    QString titleText = QString::fromStdString(notification.title);
    if (notification.count > 1) {
        titleText += QString(" (×%1)").arg(notification.count);
    }
    if (notification.dismissed) {
        titleText += "  [dismissed]";
    }
    auto* titleLabel = new QLabel(titleText, textColumn);
    titleLabel->setStyleSheet("font-weight: 600;");

    auto* messageLabel = new QLabel(QString::fromStdString(notification.message), textColumn);
    messageLabel->setStyleSheet("color: palette(mid); font-size: 11px;");

    textLayout->addWidget(titleLabel);
    textLayout->addWidget(messageLabel);

    // Genuinely locale-aware: this follows the current UI language's own
    // date/time conventions via QLocale, not one hardcoded format string.
    const auto timestamp = locale.toString(
        QDateTime::fromMSecsSinceEpoch(notification.lastUpdatedEpochMs), QLocale::ShortFormat);
    auto* timeLabel = new QLabel(timestamp, row);
    timeLabel->setStyleSheet("color: palette(mid); font-size: 10px;");

    layout->addWidget(badge);
    layout->addWidget(textColumn, 1);
    layout->addWidget(timeLabel);

    return row;
}

} // namespace

NotificationHistoryPanel::NotificationHistoryPanel(
    std::shared_ptr<core::notifications::NotificationCenter> center,
    std::shared_ptr<core::i18n::LocalizationManager> localization, QWidget* parent)
    : QWidget(parent), center_(std::move(center)), localization_(std::move(localization)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* toolbar = new QHBoxLayout();
    searchBox_ = new QLineEdit(this);
    searchBox_->setPlaceholderText(tr("Search notifications…"));
    searchBox_->setAccessibleName(tr("Search notifications"));
    silentModeCheckbox_ = new QCheckBox(tr("Silent mode"), this);
    silentModeCheckbox_->setChecked(center_->silentMode());
    auto* dismissAllButton = new QPushButton(tr("Dismiss All"), this);

    toolbar->addWidget(searchBox_, 1);
    toolbar->addWidget(silentModeCheckbox_);
    toolbar->addWidget(dismissAllButton);

    listWidget_ = new QListWidget(this);

    auto* dismissButton = new QPushButton(tr("Dismiss Selected"), this);

    layout->addLayout(toolbar);
    layout->addWidget(listWidget_, 1);
    layout->addWidget(dismissButton);

    connect(searchBox_, &QLineEdit::textChanged, this,
           &NotificationHistoryPanel::onSearchChanged);
    connect(dismissButton, &QPushButton::clicked, this,
           &NotificationHistoryPanel::onDismissSelected);
    connect(dismissAllButton, &QPushButton::clicked, this,
           &NotificationHistoryPanel::onDismissAll);
    connect(silentModeCheckbox_, &QCheckBox::toggled, this,
           &NotificationHistoryPanel::onSilentModeToggled);
    connect(center_.get(), &NotificationCenter::notificationPosted, this,
           [this](const Notification&) { refresh(); });
    connect(center_.get(), &NotificationCenter::notificationDismissed, this,
           [this](const QString&) { refresh(); });
    connect(localization_.get(), &core::i18n::LocalizationManager::localeChanged, this,
           [this](const QString&) { refresh(); });

    refresh();
}

void NotificationHistoryPanel::refresh() {
    onSearchChanged(searchBox_->text());
}

void NotificationHistoryPanel::onSearchChanged(const QString& text) {
    listWidget_->clear();
    for (const auto& notification : center_->search(text.toStdString())) {
        auto* item = new QListWidgetItem(listWidget_);
        item->setData(Qt::UserRole, QString::fromStdString(notification.id));

        auto* row = buildNotificationRow(notification, localization_->currentQLocale());
        item->setSizeHint(row->sizeHint());
        listWidget_->setItemWidget(item, row);
    }
}

void NotificationHistoryPanel::onDismissSelected() {
    auto* item = listWidget_->currentItem();
    if (item == nullptr) {
        return;
    }
    center_->dismiss(item->data(Qt::UserRole).toString().toStdString());
    refresh();
}

void NotificationHistoryPanel::onDismissAll() {
    center_->dismissAll();
    refresh();
}

void NotificationHistoryPanel::onSilentModeToggled(bool checked) {
    center_->setSilentMode(checked);
}

} // namespace nexus::ui::notifications
