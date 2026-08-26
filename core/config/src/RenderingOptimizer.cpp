#include "nexus/core/config/RenderingOptimizer.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#include <QGuiApplication>
#include <QPixmapCache>
#include <QScreen>
#include <QStyleHints>
#include <QThread>
#include <QSysInfo>

#include <algorithm>
#include <cmath>

#if defined(Q_OS_LINUX)
#include <unistd.h>
#endif

namespace nexus::core::config {

RenderingOptimizer::RenderingOptimizer(std::shared_ptr<ConfigurationManager> config, QObject* parent)
    : QObject(parent), config_(std::move(config)) {
    cachedCaps_ = detectHardwareCapabilities();
    applyOptimizationSettings();
}

HardwareCaps RenderingOptimizer::detectHardwareCapabilities() const {
    HardwareCaps caps;
    caps.cpuCores = std::max(1, QThread::idealThreadCount());

    quint64 memMb = 4096;
#if defined(Q_OS_LINUX)
    const long pages = sysconf(_SC_PHYS_PAGES);
    const long pageSize = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && pageSize > 0) {
        memMb = static_cast<quint64>((pages * pageSize) / (1024 * 1024));
    }
#endif
    caps.totalRamMb = memMb;

    if (QGuiApplication::instance()) {
        if (auto* primaryScreen = QGuiApplication::primaryScreen()) {
            caps.displayRefreshRate = primaryScreen->refreshRate();
            if (caps.displayRefreshRate <= 0.0) caps.displayRefreshRate = 60.0;
        }
    }

    caps.isLowEndDevice = (caps.cpuCores <= 2 || caps.totalRamMb <= 4096);
    return caps;
}

PerformanceMode RenderingOptimizer::performanceMode() const {
    if (!config_) return PerformanceMode::Auto;
    const std::string val = config_->get<std::string>("app.performance_mode", "auto");
    if (val == "performance") return PerformanceMode::Performance;
    if (val == "high_quality") return PerformanceMode::HighQuality;
    return PerformanceMode::Auto;
}

void RenderingOptimizer::setPerformanceMode(PerformanceMode mode) {
    if (!config_) return;
    std::string val = "auto";
    if (mode == PerformanceMode::Performance) val = "performance";
    else if (mode == PerformanceMode::HighQuality) val = "high_quality";

    config_->set<std::string>("app.performance_mode", val);
    config_->save();

    applyOptimizationSettings();
    emit performanceModeChanged(isPerformanceModeActive());
}

bool RenderingOptimizer::isPerformanceModeActive() const {
    const PerformanceMode mode = performanceMode();
    if (mode == PerformanceMode::Performance) return true;
    if (mode == PerformanceMode::HighQuality) return false;
    return cachedCaps_.isLowEndDevice;
}

bool RenderingOptimizer::shouldReduceMotion() const {
    if (config_ && config_->get<bool>("ui.reduce_motion", false)) {
        return true;
    }
    if (cachedCaps_.osReduceMotionDetected) {
        return true;
    }
    return isPerformanceModeActive();
}

double RenderingOptimizer::displayRefreshRate() const {
    if (auto* screen = QGuiApplication::primaryScreen()) {
        const double rate = screen->refreshRate();
        if (rate > 0.0) return rate;
    }
    return cachedCaps_.displayRefreshRate;
}

int RenderingOptimizer::targetFrameDurationMs() const {
    const double hz = displayRefreshRate();
    if (hz <= 0.0) return 16;
    return static_cast<int>(std::round(1000.0 / hz));
}

void RenderingOptimizer::applyOptimizationSettings() {
    const bool perfMode = isPerformanceModeActive();
    if (perfMode) {
        QPixmapCache::setCacheLimit(16384); // 16MB cache limit for low-RAM systems
    } else {
        QPixmapCache::setCacheLimit(65536); // 64MB cache limit for high-end systems
    }
}

} // namespace nexus::core::config
