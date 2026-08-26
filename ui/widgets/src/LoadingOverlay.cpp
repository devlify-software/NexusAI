#include "nexus/ui/widgets/LoadingOverlay.hpp"

#include <QPainter>
#include <QPen>
#include <QTimer>

namespace nexus::ui::widgets {

namespace {
constexpr int kSpinnerDiameter = 32;
constexpr int kSpinnerArcSpanDegrees = 100;
constexpr int kAngleStepDegrees = 30;
constexpr int kTimerIntervalMs = 100;
} // namespace

LoadingOverlay::LoadingOverlay(const QString& message, QWidget* parent)
    : QWidget(parent), message_(message) {
    timer_ = new QTimer(this);
    timer_->setInterval(kTimerIntervalMs);
    connect(timer_, &QTimer::timeout, this, [this]() {
        angle_ = (angle_ + kAngleStepDegrees) % 360;
        update();
    });
    timer_->start();
}

void LoadingOverlay::setMessage(const QString& message) {
    message_ = message;
    update();
}

void LoadingOverlay::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int centerX = width() / 2;
    const int spinnerTop = height() / 2 - kSpinnerDiameter;

    QPen pen(palette().color(QPalette::Highlight));
    pen.setWidth(3);
    pen.setCapStyle(Qt::RoundCap);
    painter.setPen(pen);

    const QRectF spinnerRect(centerX - kSpinnerDiameter / 2, spinnerTop, kSpinnerDiameter,
                             kSpinnerDiameter);
    // QPainter::drawArc angles are in 1/16ths of a degree, measured
    // counter-clockwise from the 3 o'clock position.
    painter.drawArc(spinnerRect, angle_ * 16, kSpinnerArcSpanDegrees * 16);

    painter.setPen(palette().color(QPalette::WindowText));
    const QRectF textRect(0, spinnerTop + kSpinnerDiameter + 8, width(), 24);
    painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, message_);
}

} // namespace nexus::ui::widgets
