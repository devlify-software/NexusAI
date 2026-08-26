#include "nexus/ui/widgets/AboutDialog.hpp"

#include "nexus/core/diagnostics/SystemInfo.hpp"

#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace nexus::ui::widgets {

namespace {

QWidget* buildOverviewTab(const QString& appName, const QString& appVersion) {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);

    auto* titleLabel = new QLabel(appName, widget);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: 600;");
    auto* versionLabel = new QLabel(QObject::tr("Version %1").arg(appVersion), widget);
    versionLabel->setStyleSheet("color: palette(mid);");

    const auto info = core::diagnostics::currentSystemInfo();
    auto* systemLabel = new QLabel(
        QString("%1\nQt %2 · %3 · %4")
            .arg(info.osName, info.qtVersion, info.cpuArchitecture, info.compilerInfo),
        widget);
    systemLabel->setStyleSheet("color: palette(mid); font-size: 11px;");
    systemLabel->setWordWrap(true);

    layout->addWidget(titleLabel);
    layout->addWidget(versionLabel);
    layout->addSpacing(12);
    layout->addWidget(systemLabel);
    layout->addStretch(1);
    return widget;
}

QWidget* buildCreditsTab() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);

    // Only libraries this codebase actually links against and uses in
    // real, non-scaffolded functionality.
    auto* label = new QLabel(
        QObject::tr("NexusAI is built with:\n\n"
                    "• Qt 6 — application framework and UI toolkit\n"
                    "• spdlog — logging\n"
                    "• nlohmann/json — JSON configuration and data storage\n"
                    "• GoogleTest — the test suite this project is verified against"),
        widget);
    label->setWordWrap(true);
    layout->addWidget(label);
    layout->addStretch(1);
    return widget;
}

QWidget* buildLicenseTab() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    auto* label = new QLabel(
        QObject::tr(
            "License terms have not been finalized for this project yet. This placeholder "
            "exists so the About dialog has a real License tab structure once terms are set, "
            "rather than omitting the tab and adding it later as an afterthought."),
        widget);
    label->setWordWrap(true);
    layout->addWidget(label);
    layout->addStretch(1);
    return widget;
}

} // namespace

AboutDialog::AboutDialog(const QString& appName, const QString& appVersion, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(tr("About %1").arg(appName));
    setMinimumSize(420, 320);

    auto* layout = new QVBoxLayout(this);

    auto* tabs = new QTabWidget(this);
    tabs->addTab(buildOverviewTab(appName, appVersion), tr("Overview"));
    tabs->addTab(buildCreditsTab(), tr("Credits"));
    tabs->addTab(buildLicenseTab(), tr("License"));
    layout->addWidget(tabs);

    auto* closeButton = new QPushButton(tr("Close"), this);
    closeButton->setDefault(true);
    layout->addWidget(closeButton);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

} // namespace nexus::ui::widgets
