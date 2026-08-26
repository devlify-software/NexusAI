#include "nexus/ui/devtools/DevToolsWorkspace.hpp"

#include "nexus/ui/devtools/ConfigViewerWidget.hpp"
#include "nexus/ui/devtools/DebugConsoleWidget.hpp"
#include "nexus/ui/devtools/PerformanceMonitorWidget.hpp"
#include "nexus/ui/shell/LogsPanel.hpp"
#include "nexus/ui/widgets/Breadcrumb.hpp"

#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>

namespace nexus::ui::devtools {

namespace {

QWidget* buildDeferredPlaceholder(const QString& title, const QString& reason) {
    auto* label = new QLabel(QString("%1\n\n%2").arg(title, reason));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    label->setStyleSheet("font-size: 14px; color: palette(mid);");
    return label;
}

} // namespace

DevToolsWorkspace::DevToolsWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                                     std::shared_ptr<core::commands::CommandRegistry> commands,
                                     QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 0, 0);
    layout->setSpacing(4);

    auto* breadcrumb = new ui::widgets::Breadcrumb(this);
    layout->addWidget(breadcrumb);

    auto* tabs = new QTabWidget(this);
    tabs->setDocumentMode(true);

    tabs->addTab(new ui::shell::LogsPanel(config, tabs), tr("Logs"));
    tabs->addTab(new ConfigViewerWidget(config, tabs), tr("Configuration"));
    tabs->addTab(new DebugConsoleWidget(commands, tabs), tr("Debug Console"));
    tabs->addTab(new PerformanceMonitorWidget(tabs), tr("Performance"));
    tabs->addTab(
        buildDeferredPlaceholder(tr("Event Monitor"),
                                tr("Arrives with the Event Bus (core/events is still "
                                    "scaffolded, not implemented) — a monitor over "
                                    "infrastructure that doesn't exist yet would just be "
                                    "decoration.")),
        tr("Event Monitor"));
    tabs->addTab(
        buildDeferredPlaceholder(tr("Plugin Monitor"),
                                tr("Arrives with the Plugin System (core/plugins is still "
                                    "scaffolded, not implemented).")),
        tr("Plugin Monitor"));

    auto updateBreadcrumb = [breadcrumb, tabs](int index) {
        breadcrumb->setSegments({tr("Developer Tools"), tabs->tabText(index)});
    };
    updateBreadcrumb(tabs->currentIndex());
    connect(tabs, &QTabWidget::currentChanged, this, updateBreadcrumb);

    layout->addWidget(tabs);
}

} // namespace nexus::ui::devtools
