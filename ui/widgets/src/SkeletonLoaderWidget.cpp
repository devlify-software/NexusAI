#include "nexus/ui/widgets/SkeletonLoaderWidget.hpp"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>

namespace nexus::ui::widgets {

SkeletonLoaderWidget::SkeletonLoaderWidget(SkeletonType type, QWidget* parent)
    : QWidget(parent), type_(type) {
    setMinimumHeight(120);

    connect(&timer_, &QTimer::timeout, this, [this]() {
        shimmerOffset_ += 0.05;
        if (shimmerOffset_ > 1.5) shimmerOffset_ = -0.5;
        update();
    });
    timer_.start(33); // 30fps animation for smooth shimmer
}

void SkeletonLoaderWidget::setShimmerSpeed(int intervalMs) {
    timer_.setInterval(intervalMs);
}

void SkeletonLoaderWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRect r = rect();
    const int w = r.width();

    QLinearGradient shimmerGrad(0, 0, w, 0);
    const double posMid = std::clamp(shimmerOffset_, 0.0, 1.0);
    const double posStart = std::max(0.0, posMid - 0.2);
    const double posEnd = std::min(1.0, posMid + 0.2);

    shimmerGrad.setColorAt(posStart, QColor(255, 255, 255, 12));
    shimmerGrad.setColorAt(posMid, QColor(255, 255, 255, 35));
    shimmerGrad.setColorAt(posEnd, QColor(255, 255, 255, 12));

    painter.setPen(Qt::NoPen);

    if (type_ == SkeletonType::TextRows) {
        const int rowHeight = 16;
        const int spacing = 12;
        int y = 16;
        for (int i = 0; i < 4 && (y + rowHeight) < r.height(); ++i) {
            const int widthFactor = (i % 2 == 0) ? (w - 40) : (w - 120);
            QPainterPath path;
            path.addRoundedRect(20, y, widthFactor, rowHeight, 4, 4);
            painter.fillPath(path, shimmerGrad);
            y += rowHeight + spacing;
        }
    } else if (type_ == SkeletonType::DashboardGrid) {
        const int cardW = (w - 48) / 3;
        const int cardH = 90;
        for (int c = 0; c < 3; ++c) {
            QPainterPath path;
            path.addRoundedRect(16 + c * (cardW + 8), 16, cardW, cardH, 8, 8);
            painter.fillPath(path, shimmerGrad);
        }
    } else {
        // CardList
        const int itemH = 64;
        int y = 12;
        for (int i = 0; i < 3 && (y + itemH) < r.height(); ++i) {
            QPainterPath path;
            path.addRoundedRect(16, y, w - 32, itemH, 8, 8);
            painter.fillPath(path, shimmerGrad);
            y += itemH + 12;
        }
    }
}

} // namespace nexus::ui::widgets
