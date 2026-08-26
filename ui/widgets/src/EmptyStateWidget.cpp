#include "nexus/ui/widgets/EmptyStateWidget.hpp"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace nexus::ui::widgets {

EmptyStateWidget::EmptyStateWidget(const QString& title, const QString& message, QWidget* parent)
    : QFrame(parent) {
    setObjectName("infoCard"); // reuse the shell's existing card styling

    auto* layout = new QVBoxLayout(this);

    titleLabel_ = new QLabel(title, this);
    titleLabel_->setObjectName("infoCardTitle");

    messageLabel_ = new QLabel(message, this);
    messageLabel_->setWordWrap(true);
    messageLabel_->setObjectName("infoCardSubtitle");

    layout->addWidget(titleLabel_);
    layout->addWidget(messageLabel_);
    layout->addStretch(1);
}

void EmptyStateWidget::setAction(const QString& label, std::function<void()> callback) {
    if (actionButton_ == nullptr) {
        actionButton_ = new QPushButton(this);
        // Insert before the trailing stretch (last item in the layout).
        qobject_cast<QVBoxLayout*>(layout())->insertWidget(layout()->count() - 1, actionButton_);
    }
    actionButton_->setText(label);
    disconnect(actionButton_, &QPushButton::clicked, nullptr, nullptr);
    connect(actionButton_, &QPushButton::clicked, this,
           [callback]() {
               if (callback) {
                   callback();
               }
           });
}

} // namespace nexus::ui::widgets
