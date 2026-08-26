#include "nexus/ui/widgets/Breadcrumb.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace nexus::ui::widgets {

Breadcrumb::Breadcrumb(QWidget* parent) : QWidget(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addStretch(1); // placeholder until setSegments() is called
}

void Breadcrumb::setSegments(const QStringList& segments) {
    segments_ = segments;
    rebuild();
}

void Breadcrumb::rebuild() {
    // Clear all existing children (segments + separators + stretch).
    QLayoutItem* child;
    while ((child = layout()->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    auto* layout = qobject_cast<QHBoxLayout*>(this->layout());
    for (int i = 0; i < segments_.size(); ++i) {
        const bool isLast = (i == segments_.size() - 1);

        if (isLast) {
            auto* label = new QLabel(segments_[i], this);
            label->setStyleSheet("font-weight: 600;");
            layout->addWidget(label);
        } else {
            auto* button = new QPushButton(segments_[i], this);
            button->setFlat(true);
            button->setCursor(Qt::PointingHandCursor);
            button->setStyleSheet(
                "QPushButton { border: none; color: palette(link); text-decoration: underline; }"
                "QPushButton:hover { color: palette(link-visited); }");
            const int index = i;
            connect(button, &QPushButton::clicked, this,
                   [this, index]() { emit segmentClicked(index); });
            layout->addWidget(button);

            auto* separator = new QLabel("›", this);
            separator->setStyleSheet("color: palette(mid);");
            layout->addWidget(separator);
        }
    }

    layout->addStretch(1);
}

} // namespace nexus::ui::widgets
