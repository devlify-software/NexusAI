#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
class QTimer;
QT_END_NAMESPACE

namespace nexus::ui::widgets {

/// A simple loading indicator: an animated spinning arc plus a message,
/// centered in whatever space it's given. Meant to be shown temporarily
/// while something real is in flight (e.g. a subprocess starting up) and
/// then hidden/deleted by the caller — it doesn't know what it's waiting
/// for or dismiss itself.
class LoadingOverlay final : public QWidget {
    Q_OBJECT

public:
    explicit LoadingOverlay(const QString& message, QWidget* parent = nullptr);

    void setMessage(const QString& message);
    [[nodiscard]] QString message() const { return message_; }

    /// Current spinner angle in degrees [0, 360) — exposed mainly so tests
    /// can confirm the animation is actually advancing over time.
    [[nodiscard]] int spinnerAngle() const { return angle_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString message_;
    QTimer* timer_ = nullptr;
    int angle_ = 0;
};

} // namespace nexus::ui::widgets
