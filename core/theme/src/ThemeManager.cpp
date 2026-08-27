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

    // Converts a "#RRGGBB" token into "r, g, b" for use inside rgba(...).
    // Added so accent-tinted translucent surfaces (quick-launch tile,
    // table row selection) follow whichever theme is active instead of a
    // literal cyan value baked in regardless of theme.
    const auto rgbTriplet = [](const std::string& hex) {
        if (hex.size() != 7 || hex[0] != '#') {
            return QString("0, 0, 0");
        }
        bool ok = false;
        const int r = QString::fromStdString(hex.substr(1, 2)).toInt(&ok, 16);
        const int g = QString::fromStdString(hex.substr(3, 2)).toInt(&ok, 16);
        const int b = QString::fromStdString(hex.substr(5, 2)).toInt(&ok, 16);
        return QString("%1, %2, %3").arg(r).arg(g).arg(b);
    };
    const QString accentRgb = rgbTriplet(c.accent);

    return QString(R"(
        QMainWindow, QWidget#centralArea {
            background-color: %1;
        }
        QWidget {
            color: %6;
            font-size: %12px;
            font-family: 'Inter', 'Geist', 'Segoe UI', system-ui, -apple-system, sans-serif;
        }
        QLabel#pageTitle {
            font-size: 26px;
            font-weight: 600;
            color: %6;
            letter-spacing: -0.5px;
        }
        QLabel#pageSubtitle {
            font-size: 13px;
            color: %7;
            margin-top: 2px;
        }
        QLabel#headerTitle {
            font-size: %13px;
            font-weight: 600;
            letter-spacing: 0.5px;
            color: %5;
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
            padding: %8px 12px;
            border-radius: %10px;
            margin: 3px 8px;
            font-weight: 500;
            font-size: 13px;
        }
        QListWidget#sidebar::item:selected {
            background-color: %5;
            color: %17;
            font-weight: 700;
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
            font-family: 'JetBrains Mono', 'IBM Plex Mono', 'Consolas', monospace;
        }
        QLineEdit, QTextEdit, QPlainTextEdit {
            background-color: %2;
            border: 1px solid %4;
            border-radius: %10px;
            padding: 8px 12px;
            color: %6;
            font-size: 13px;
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
            padding: 8px 16px;
            color: %6;
            font-weight: 500;
            font-size: 13px;
        }
        QPushButton:hover {
            background-color: %5;
            border-color: %5;
            color: %17;
        }
        QPushButton:pressed {
            background-color: %5;
            color: %17;
        }
        QPushButton#primaryBtn {
            background-color: %5;
            border: 1px solid %5;
            color: %17;
            font-weight: 700;
        }
        QPushButton#primaryBtn:hover {
            background-color: %18;
            border-color: %18;
        }
        QPushButton#dangerBtn {
            background-color: %19;
            border: 1px solid %19;
            color: %17;
            font-weight: 600;
        }
        QPushButton#dangerBtn:hover {
            background-color: %19;
        }
        QPushButton#successBtn {
            background-color: %20;
            border: 1px solid %20;
            color: %17;
            font-weight: 600;
        }
        QPushButton#successBtn:hover {
            background-color: %20;
        }

        /* Quick Launch Tile Styling */
        QPushButton#quickLaunchPrimaryTile {
            background-color: rgba(%21, 0.08);
            border: 1px solid rgba(%21, 0.35);
            border-radius: 12px;
            padding: 14px;
            color: %6;
            font-weight: 600;
            font-size: 13px;
            text-align: left;
        }
        QPushButton#quickLaunchPrimaryTile:hover {
            background-color: rgba(%21, 0.2);
            border-color: %5;
            color: %6;
        }
        QPushButton#quickLaunchSecondaryTile {
            background-color: %2;
            border: 1px solid %4;
            border-radius: 12px;
            padding: 12px;
            color: %6;
            font-weight: 500;
            font-size: 13px;
            text-align: left;
        }
        QPushButton#quickLaunchSecondaryTile:hover {
            background-color: %3;
            border-color: %5;
            color: %5;
        }

        /* Tabs & Panels */
        QTabWidget::pane {
            border: 1px solid %4;
            background-color: %2;
            border-radius: %11px;
            margin-top: -1px;
        }
        QTabBar::tab {
            background-color: %2;
            color: %7;
            padding: 8px 18px;
            font-weight: 600;
            font-size: 12px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            border: 1px solid %4;
            margin-right: 4px;
        }
        QTabBar::tab:selected {
            background-color: %5;
            color: %17;
            border-color: %5;
        }
        QTabBar::tab:hover:!selected {
            background-color: %3;
            color: %6;
        }

        /* Tables & Trees */
        QTableWidget, QTreeView, QTreeWidget, QListWidget {
            background-color: %2;
            border: 1px solid %4;
            border-radius: %11px;
            gridline-color: %4;
            color: %6;
            outline: none;
        }
        QHeaderView::section {
            background-color: %3;
            color: %7;
            padding: 8px 12px;
            font-weight: 600;
            font-size: 11px;
            text-transform: uppercase;
            letter-spacing: 0.5px;
            border: none;
            border-bottom: 1px solid %4;
            border-right: 1px solid %4;
        }
        QTableWidget::item, QTreeView::item, QTreeWidget::item {
            padding: 8px 12px;
            border-bottom: 1px solid %4;
        }
        QTableWidget::item:selected, QTreeView::item:selected, QTreeWidget::item:selected {
            background-color: rgba(%21, 0.15);
            color: %6;
        }

        /* Controls */
        QComboBox {
            background-color: %2;
            border: 1px solid %4;
            border-radius: %10px;
            padding: 6px 12px;
            color: %6;
            font-size: 13px;
        }
        QComboBox:hover {
            border-color: %5;
        }
        QComboBox QAbstractItemView {
            background-color: %2;
            border: 1px solid %4;
            selection-background-color: %5;
            color: %6;
            border-radius: 8px;
        }
        QGroupBox {
            font-weight: 600;
            font-size: 14px;
            color: %6;
            border: 1px solid %4;
            border-radius: 12px;
            margin-top: 14px;
            padding-top: 18px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            left: 14px;
            background-color: %1;
            color: %6;
        }

        /* Workspace Header Frame & Card Containers */
        QFrame#workspaceHeader {
            background-color: %2;
            border: 1px solid %4;
            border-radius: 12px;
            padding: 16px 20px;
        }
        QLabel#workspaceTitle {
            font-size: 18px;
            font-weight: 600;
            color: %6;
        }
        QLabel#workspaceSubtitle {
            font-size: 13px;
            color: %7;
        }
        QFrame#cardFrame {
            background-color: %2;
            border: 1px solid %4;
            border-radius: 12px;
            padding: 16px;
        }

        QDockWidget {
            border: 1px solid %4;
        }
        QDockWidget::title {
            background: %2;
            padding-left: 12px;
            padding-top: 6px;
            border-bottom: 1px solid %4;
            font-weight: 600;
            font-size: 13px;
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
            min-height: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: %5;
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
            min-width: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: %5;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QFrame#infoCard {
            background-color: %2;
            border: 1px solid %4;
            border-radius: 12px;
            padding: 16px;
        }
        QFrame#infoCard:hover {
            border-color: %5;
            background-color: %3;
        }
        QLabel#infoCardTitle {
            color: %7;
            font-size: 12px;
            font-weight: 500;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        QLabel#infoCardValue {
            color: %6;
            font-size: 18px;
            font-weight: 700;
            font-family: 'JetBrains Mono', 'IBM Plex Mono', 'Consolas', monospace;
            margin-top: 4px;
        }
        QLabel#infoCardSubtitle {
            color: %7;
            font-size: 11px;
            margin-top: 2px;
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
        .arg(scaled(11))                                 // %16
        .arg(QString::fromStdString(c.textOnAccent))    // %17
        .arg(QString::fromStdString(c.accentHover))     // %18
        .arg(QString::fromStdString(c.error))           // %19
        .arg(QString::fromStdString(c.success))         // %20
        .arg(accentRgb);                                 // %21
}

} // namespace nexus::core::theme
