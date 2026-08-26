#pragma once

#include <QWidget>

namespace nexus::ui::shell {
class InfoCard;
}

namespace nexus::ui::devtools {

/// Shows this process's own resource usage (see
/// core::diagnostics::ProcessMetrics), refreshed on a timer. Only
/// implemented on Linux today — on other platforms each card shows "Not
/// available on this platform yet" rather than a fabricated number.
class PerformanceMonitorWidget final : public QWidget {
    Q_OBJECT

public:
    explicit PerformanceMonitorWidget(QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    ui::shell::InfoCard* memoryCard_ = nullptr;
    ui::shell::InfoCard* threadCard_ = nullptr;
    ui::shell::InfoCard* cpuTimeCard_ = nullptr;
};

} // namespace nexus::ui::devtools
