#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace nexus::ui::widgets {

PageHeaderWidget::PageHeaderWidget(const QString& title, const QString& subtitle, QWidget* parent)
    : QFrame(parent) {
    setObjectName("workspaceHeader");
    setFrameShape(QFrame::StyledPanel);

    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 14, 16, 14);
    mainLayout->setSpacing(12);

    auto* titleContainer = new QWidget(this);
    auto* titleLayout = new QVBoxLayout(titleContainer);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(2);

    titleLabel_ = new QLabel(title, titleContainer);
    titleLabel_->setObjectName("workspaceTitle");
    titleLabel_->setStyleSheet("font-size: 18px; font-weight: 600; color: #E0F7FC; font-family: 'Inter', 'Geist', 'Segoe UI', sans-serif;");

    subtitleLabel_ = new QLabel(subtitle, titleContainer);
    subtitleLabel_->setObjectName("workspaceSubtitle");
    subtitleLabel_->setStyleSheet("font-size: 12px; color: #7DD3FC; font-family: 'Inter', 'Geist', 'Segoe UI', sans-serif;");
    subtitleLabel_->setVisible(!subtitle.isEmpty());

    titleLayout->addWidget(titleLabel_);
    titleLayout->addWidget(subtitleLabel_);

    actionsLayout_ = new QHBoxLayout();
    actionsLayout_->setContentsMargins(0, 0, 0, 0);
    actionsLayout_->setSpacing(8);

    mainLayout->addWidget(titleContainer);
    mainLayout->addStretch(1);
    mainLayout->addLayout(actionsLayout_);
}

void PageHeaderWidget::setTitle(const QString& title) {
    titleLabel_->setText(title);
}

void PageHeaderWidget::setSubtitle(const QString& subtitle) {
    subtitleLabel_->setText(subtitle);
    subtitleLabel_->setVisible(!subtitle.isEmpty());
}

void PageHeaderWidget::addActionWidget(QWidget* widget) {
    if (widget) {
        actionsLayout_->addWidget(widget);
    }
}

} // namespace nexus::ui::widgets
