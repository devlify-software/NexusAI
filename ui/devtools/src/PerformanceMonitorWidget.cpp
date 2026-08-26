#include "nexus/ui/devtools/PerformanceMonitorWidget.hpp"

#include "nexus/core/diagnostics/ProcessMetrics.hpp"
#include "nexus/ui/shell/InfoCard.hpp"

#include <QGridLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

namespace nexus::ui::devtools {

using core::diagnostics::currentProcessMetrics;
using ui::shell::InfoCard;

PerformanceMonitorWidget::PerformanceMonitorWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);

    layout->addWidget(new QLabel(
        tr("This process's own resource usage (not system-wide)."), this));

    auto* grid = new QGridLayout();
    memoryCard_ = new InfoCard(tr("Resident Memory"), this);
    threadCard_ = new InfoCard(tr("Thread Count"), this);
    cpuTimeCard_ = new InfoCard(tr("Cumulative CPU Time"), this);
    cpuTimeCard_->setSubtitle(tr("total, since process start — not a rate"));

    grid->addWidget(memoryCard_, 0, 0);
    grid->addWidget(threadCard_, 0, 1);
    grid->addWidget(cpuTimeCard_, 0, 2);

    layout->addLayout(grid);
    layout->addStretch(1);

    auto* timer = new QTimer(this);
    timer->setInterval(2000);
    connect(timer, &QTimer::timeout, this, &PerformanceMonitorWidget::refresh);
    timer->start();

    refresh();
}

void PerformanceMonitorWidget::refresh() {
    const auto metrics = currentProcessMetrics();

    if (metrics.residentMemoryBytes.has_value()) {
        const double megabytes = static_cast<double>(*metrics.residentMemoryBytes) / (1024.0 * 1024.0);
        memoryCard_->setValue(QString::number(megabytes, 'f', 1) + " MB");
    } else {
        memoryCard_->setValue(tr("Not available on this platform yet"));
    }

    if (metrics.threadCount.has_value()) {
        threadCard_->setValue(QString::number(*metrics.threadCount));
    } else {
        threadCard_->setValue(tr("Not available on this platform yet"));
    }

    if (metrics.cpuTimeSeconds.has_value()) {
        cpuTimeCard_->setValue(QString::number(*metrics.cpuTimeSeconds, 'f', 2) + " s");
    } else {
        cpuTimeCard_->setValue(tr("Not available on this platform yet"));
    }
}

} // namespace nexus::ui::devtools
