#pragma once

#include <QObject>
#include <QString>
#include <memory>

namespace nexus::core::config {

class ConfigurationManager;

enum class PerformanceMode {
    Auto,
    HighQuality,
    Performance
};

struct HardwareCaps {
    int cpuCores = 1;
    quint64 totalRamMb = 4096;
    bool isLowEndDevice = false;
    bool osReduceMotionDetected = false;
    double displayRefreshRate = 60.0;
};

class RenderingOptimizer final : public QObject {
    Q_OBJECT

public:
    explicit RenderingOptimizer(std::shared_ptr<ConfigurationManager> config, QObject* parent = nullptr);
    ~RenderingOptimizer() override = default;

    [[nodiscard]] HardwareCaps detectHardwareCapabilities() const;

    [[nodiscard]] PerformanceMode performanceMode() const;
    void setPerformanceMode(PerformanceMode mode);

    [[nodiscard]] bool isPerformanceModeActive() const;
    [[nodiscard]] bool shouldReduceMotion() const;

    [[nodiscard]] double displayRefreshRate() const;
    [[nodiscard]] int targetFrameDurationMs() const;

    void applyOptimizationSettings();

signals:
    void performanceModeChanged(bool isPerformanceActive);
    void reduceMotionChanged(bool reduceMotion);

private:
    std::shared_ptr<ConfigurationManager> config_;
    mutable HardwareCaps cachedCaps_;
};

} // namespace nexus::core::config
