#include "nexus/ui/widgets/BadgeWidget.hpp"

namespace nexus::ui::widgets {

namespace {
QString colorForVariant(BadgeWidget::Variant variant) {
    switch (variant) {
        case BadgeWidget::Variant::Neutral:  return "#6b7076";
        case BadgeWidget::Variant::Info:     return "#3a6fd8";
        case BadgeWidget::Variant::Success:  return "#2e8b52";
        case BadgeWidget::Variant::Warning:  return "#b9791f";
        case BadgeWidget::Variant::Error:    return "#c23b31";
        case BadgeWidget::Variant::Critical: return "#8e1f1f";
    }
    return "#6b7076";
}
} // namespace

BadgeWidget::BadgeWidget(const QString& text, Variant variant, QWidget* parent)
    : QLabel(text, parent), variant_(variant) {
    setAlignment(Qt::AlignCenter);
    applyStyle();
}

void BadgeWidget::setVariant(Variant variant) {
    variant_ = variant;
    applyStyle();
}

void BadgeWidget::applyStyle() {
    setStyleSheet(QString("QLabel { background-color: %1; color: white; "
                          "border-radius: 8px; padding: 2px 8px; font-size: 11px; "
                          "font-weight: 600; }")
                     .arg(colorForVariant(variant_)));
}

} // namespace nexus::ui::widgets
