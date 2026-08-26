#pragma once

#include <QLabel>

namespace nexus::ui::widgets {

/// A small colored pill label (e.g. a severity tag). Reused wherever a
/// short categorical label needs a consistent, theme-independent look —
/// e.g. the notification history's severity tags.
class BadgeWidget final : public QLabel {
    Q_OBJECT

public:
    enum class Variant { Neutral, Info, Success, Warning, Error, Critical };

    explicit BadgeWidget(const QString& text, Variant variant = Variant::Neutral,
                        QWidget* parent = nullptr);

    void setVariant(Variant variant);
    [[nodiscard]] Variant variant() const noexcept { return variant_; }

private:
    void applyStyle();

    Variant variant_;
};

} // namespace nexus::ui::widgets
