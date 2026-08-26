#include "nexus/core/theme/ThemeManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QGuiApplication>
#include <QPalette>

#include <algorithm>
#include <cmath>

namespace nexus::core::theme {

ThemeManager::ThemeManager(std::shared_ptr<core::config::ConfigurationManager> config,
                           QObject* parent)
    : QObject(parent), config_(std::move(config)) {
    const auto stored = config_->get<std::string>("ui.theme", "dark");
    metrics_.fontScale = config_->get<double>("ui.fontScale", 1.0);
    applyTheme(themeModeFromString(stored), /*persist=*/false);
}

ThemeMode ThemeManager::resolveAuto(ThemeMode mode) {
    if (mode != ThemeMode::Auto) {
        return mode;
    }
    // Qt 6.4 doesn't expose QStyleHints::colorScheme() (added in 6.5), so we
    // infer from the platform's reported window color instead: a dark
    // window background implies a dark system theme.
    const QColor windowColor = QGuiApplication::palette().color(QPalette::Window);
    return windowColor.lightness() < 128 ? ThemeMode::Dark : ThemeMode::Light;
}

void ThemeManager::applyTheme(ThemeMode mode, bool persist) {
    mode_ = mode;
    resolvedMode_ = resolveAuto(mode);

    if (resolvedMode_ == ThemeMode::Dark) {
        colors_ = darkColorTokens();
    } else if (resolvedMode_ == ThemeMode::HighContrast) {
        colors_ = highContrastColorTokens();
    } else {
        colors_ = lightColorTokens();
    }

    const double preservedFontScale = metrics_.fontScale;
    metrics_ = defaultMetricTokens();
    metrics_.fontScale = preservedFontScale;

    if (persist) {
        config_->set<std::string>("ui.theme", themeModeToString(mode_));
        config_->save();
    }

    emit themeChanged(resolvedMode_);
}

void ThemeManager::setFontScale(double scale) {
    const double clamped = std::clamp(scale, 0.8, 1.6);
    metrics_.fontScale = clamped;
    config_->set<double>("ui.fontScale", clamped);
    config_->save();
    emit fontScaleChanged(clamped);
}

QString ThemeManager::buildStylesheet(const ColorTokens& c, const MetricTokens& m) {
    const auto scaled = [scale = m.fontScale](int basePx) {
        return static_cast<int>(std::lround(basePx * scale));
    };

    return QString(R"(
        QMainWindow, QWidget#centralArea {
            background-color: %1;
        }
        QWidget {
            color: %6;
            font-size: %12px;
            font-family: 'Inter', 'Segoe UI', system-ui, -apple-system, sans-serif;
        }
        QLabel#headerTitle {
            font-size: %13px;
            font-weight: 600;
            color: %6;
        }
        QListWidget#sidebar {
            background-color: %2;
            border: none;
            border-right: 1px solid %4;
        }
        QListWidget#sidebar:focus {
            outline: none;
            border-right: 2px solid %5;
        }
        QListWidget#sidebar::item {
            padding: %8px %9px;
            border-radius: %10px;
            margin: 3px 8px;
            font-weight: 500;
        }
        QListWidget#sidebar::item:selected {
            background-color: %5;
            color: #FFFFFF;
            font-weight: 600;
        }
        QListWidget#sidebar::item:hover:!selected {
            background-color: %3;
            color: %6;
        }
        QFrame#headerBar {
            background-color: %2;
            border-bottom: 1px solid %4;
        }
        QStatusBar {
            background-color: %2;
            border-top: 1px solid %4;
            color: %7;
            font-size: 11px;
        }
        QLineEdit, QTextEdit, QPlainTextEdit {
            background-color: %2;
            border: 1px solid %4;
            border-radius: %10px;
            padding: 8px 12px;
            color: %6;
            selection-background-color: %5;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
            border: 1px solid %5;
            background-color: %2;
        }
        QPushButton {
            background-color: %3;
            border: 1px solid %4;
            border-radius: %10px;
            padding: 7px 14px;
            color: %6;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: %5;
            border-color: %5;
            color: #FFFFFF;
        }
        QPushButton:pressed {
            background-color: %5;
            color: #FFFFFF;
        }
        QPushButton#primaryBtn {
            background-color: %5;
            border: 1px solid %5;
            color: #FFFFFF;
            font-weight: 600;
        }
        QPushButton#primaryBtn:hover {
            background-color: #2563EB;
            border-color: #2563EB;
        }
        QDockWidget {
            titlebar-close-icon: url(close.png);
            titlebar-normal-icon: url(undock.png);
            border: 1px solid %4;
        }
        QDockWidget::title {
            background: %2;
            padding-left: 10px;
            padding-top: 4px;
            border-bottom: 1px solid %4;
            font-weight: 600;
        }
        QScrollBar:vertical {
            border: none;
            background: %1;
            width: 8px;
            margin: 0px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical {
            background: %4;
            min-height: 20px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: %7;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            border: none;
            background: %1;
            height: 8px;
            margin: 0px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal {
            background: %4;
            min-width: 20px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: %7;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QFrame#infoCard {
            background-color: %2;
            border: 1px solid %4;
            border-radius: %11px;
        }
        QLabel#infoCardTitle {
            color: %7;
            font-size: %14px;
            font-weight: 500;
        }
        QLabel#infoCardValue {
            color: %6;
            font-size: %15px;
            font-weight: 600;
        }
        QLabel#infoCardSubtitle {
            color: %7;
            font-size: %16px;
        }
    )")
        .arg(QString::fromStdString(c.background))     // %1
        .arg(QString::fromStdString(c.surface))         // %2
        .arg(QString::fromStdString(c.surfaceElevated))// %3
        .arg(QString::fromStdString(c.border))          // %4
        .arg(QString::fromStdString(c.accent))          // %5
        .arg(QString::fromStdString(c.textPrimary))     // %6
        .arg(QString::fromStdString(c.textSecondary))   // %7
        .arg(m.spacingSm)                                // %8
        .arg(m.spacingMd)                                // %9
        .arg(m.radiusSm)                                 // %10
        .arg(m.radiusMd)                                 // %11
        .arg(scaled(13))                                 // %12
        .arg(scaled(15))                                 // %13
        .arg(scaled(12))                                 // %14
        .arg(scaled(22))                                 // %15
        .arg(scaled(11));                                // %16
}

} // namespace nexus::core::theme
