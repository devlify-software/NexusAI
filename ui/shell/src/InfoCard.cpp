#include "nexus/ui/shell/InfoCard.hpp"

#include <QLabel>
#include <QVBoxLayout>

namespace nexus::ui::shell {

InfoCard::InfoCard(const QString& title, QWidget* parent) : QFrame(parent) {
    setObjectName("infoCard");
    setFrameShape(QFrame::StyledPanel);
    setMinimumWidth(180);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);

    auto* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName("infoCardTitle");

    valueLabel_ = new QLabel("—", this);
    valueLabel_->setObjectName("infoCardValue");

    subtitleLabel_ = new QLabel(this);
    subtitleLabel_->setObjectName("infoCardSubtitle");
    subtitleLabel_->setVisible(false);

    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel_);
    layout->addWidget(subtitleLabel_);
}

void InfoCard::setValue(const QString& value) {
    valueLabel_->setText(value);
}

void InfoCard::setSubtitle(const QString& subtitle) {
    subtitleLabel_->setText(subtitle);
    subtitleLabel_->setVisible(!subtitle.isEmpty());
}

} // namespace nexus::ui::shell
