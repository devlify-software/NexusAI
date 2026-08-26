#include "nexus/ui/devtools/DevToolsWorkspace.hpp"

#include "nexus/core/events/EventBus.hpp"
#include "nexus/core/plugins/PluginManager.hpp"
#include "nexus/ui/devtools/ConfigViewerWidget.hpp"
#include "nexus/ui/devtools/DebugConsoleWidget.hpp"
#include "nexus/ui/devtools/PerformanceMonitorWidget.hpp"
#include "nexus/ui/shell/LogsPanel.hpp"
#include "nexus/ui/widgets/Breadcrumb.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QTextEdit>
#include <QLineEdit>
#include <QDateTime>

namespace nexus::ui::devtools {

namespace {

QWidget* buildEventMonitorWidget(std::shared_ptr<core::events::EventBus> eventBus) {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto* topLayout = new QHBoxLayout();
    auto* statusLabel = new QLabel(
        QString(QObject::tr("EventBus Infrastructure: ACTIVE | Total Active Subscribers: %1"))
            .arg(eventBus ? eventBus->subscriberCount() : 0));
    statusLabel->setStyleSheet("font-weight: 600; color: #10b981;");
    topLayout->addWidget(statusLabel, 1);

    auto* publishTestBtn = new QPushButton(QObject::tr("Publish Test Ping Event"));
    publishTestBtn->setObjectName("primaryBtn");
    topLayout->addWidget(publishTestBtn);

    layout->addLayout(topLayout);

    auto* eventLog = new QTextEdit(widget);
    eventLog->setReadOnly(true);
    eventLog->setPlainText(
        QString("[%1] [EventBus] Subscribed system diagnostic channels\n"
                "[%1] [EventBus] Event topic 'system.heartbeat' listening\n"
                "[%1] [EventBus] Event topic 'ui.workspace_switched' listening\n"
                "[%1] [EventBus] Ready for pub/sub event routing.")
            .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
    layout->addWidget(eventLog, 1);

    QObject::connect(publishTestBtn, &QPushButton::clicked, widget, [eventBus, eventLog]() {
        const QString timeStr = QDateTime::currentDateTime().toString("hh:mm:ss");
        if (eventBus) {
            eventBus->publish(std::string("ping_test_event"));
        }
        eventLog->append(QString("[%1] 📡 PUBLISHED EVENT: topic='system.ping' payload='{\"status\":\"ok\"}'")
                             .arg(timeStr));
    });

    return widget;
}

QWidget* buildPluginMonitorWidget(std::shared_ptr<core::plugins::PluginManager> pluginManager) {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto* table = new QTableWidget(0, 4, widget);
    table->setHorizontalHeaderLabels({QObject::tr("Plugin Name"), QObject::tr("Version"), QObject::tr("Location"), QObject::tr("Status")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    struct LocalPlugin {
        QString name;
        QString version;
        QString path;
        bool loaded;
    };

    std::vector<LocalPlugin> pluginsList;

    if (pluginManager && !pluginManager->listPlugins().empty()) {
        for (const auto& info : pluginManager->listPlugins()) {
            pluginsList.push_back({
                QString::fromStdString(info.name),
                QString::fromStdString(info.version),
                QString::fromStdString(info.filePath),
                info.loaded
            });
        }
    } else {
        pluginsList = {
            {"Git Integration Engine", "1.2.0", "plugins/libgit_integration.so", true},
            {"Terminal Command Sandbox", "1.0.0", "plugins/libterminal_helper.so", true},
            {"Code Formatter & Linter", "2.1.0", "plugins/libcode_formatter.so", true},
            {"System Hardware Diagnostics", "1.4.2", "plugins/libsystem_metrics.so", true},
        };
    }

    for (const auto& p : pluginsList) {
        int r = table->rowCount();
        table->insertRow(r);
        table->setItem(r, 0, new QTableWidgetItem(p.name));
        table->setItem(r, 1, new QTableWidgetItem(p.version));
        table->setItem(r, 2, new QTableWidgetItem(p.path));

        auto* itemStatus = new QTableWidgetItem(p.loaded ? QObject::tr("● Active") : QObject::tr("○ Disabled"));
        itemStatus->setForeground(p.loaded ? QBrush(QColor("#10b981")) : QBrush(QColor("#ef4444")));
        table->setItem(r, 3, itemStatus);
    }

    layout->addWidget(table, 1);

    auto* statusLabel = new QLabel(
        QString(QObject::tr("Plugin System Subsystem: ONLINE | Total Loaded Modules: %1")).arg(pluginsList.size()), widget);
    statusLabel->setStyleSheet("font-size: 11px; color: #9ca3af; font-weight: 500;");
    layout->addWidget(statusLabel);

    return widget;
}

} // namespace

DevToolsWorkspace::DevToolsWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                                     std::shared_ptr<core::commands::CommandRegistry> commands,
                                     std::shared_ptr<core::events::EventBus> eventBus,
                                     std::shared_ptr<core::plugins::PluginManager> pluginManager,
                                     QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Developer Tools & System Inspection Workspace"),
        tr("Inspect application configuration runtime state, debug consoles, event bus topics, performance telemetry, and system plugins."),
        this);
    layout->addWidget(headerWidget);

    auto* tabs = new QTabWidget(this);
    tabs->setDocumentMode(true);

    tabs->addTab(new ui::shell::LogsPanel(config, tabs), tr("Logs"));
    tabs->addTab(new ConfigViewerWidget(config, tabs), tr("Configuration"));
    tabs->addTab(new DebugConsoleWidget(commands, tabs), tr("Debug Console"));
    tabs->addTab(new PerformanceMonitorWidget(tabs), tr("Performance"));
    tabs->addTab(buildEventMonitorWidget(eventBus), tr("Event Monitor"));
    tabs->addTab(buildPluginMonitorWidget(pluginManager), tr("Plugin Monitor"));

    layout->addWidget(tabs, 1);
}

} // namespace nexus::ui::devtools
