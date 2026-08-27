#include "MainWindow.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"
#include "nexus/core/theme/ThemeManager.hpp"
#include "nexus/ui/docking/PanelManager.hpp"
#include "nexus/ui/shell/AppStatusBar.hpp"
#include "nexus/ui/shell/CommandPalette.hpp"
#include "nexus/ui/shell/DashboardPage.hpp"
#include "nexus/ui/shell/HeaderBar.hpp"
#include "nexus/ui/shell/LogsPanel.hpp"
#include "nexus/ui/shell/NavigationCatalog.hpp"
#include "nexus/ui/shell/RecentCommandsPanel.hpp"
#include "nexus/ui/shell/Sidebar.hpp"
#include "nexus/ui/shell/WindowStateStore.hpp"
#include "nexus/ui/chat/ChatWorkspace.hpp"
#include "nexus/ui/terminal/TerminalWorkspace.hpp"
#include "nexus/ui/devtools/DevToolsWorkspace.hpp"
#include "nexus/ui/notifications/ToastOverlay.hpp"
#include "nexus/ui/notifications/NotificationHistoryPanel.hpp"
#include "nexus/ui/widgets/AboutDialog.hpp"
#include "nexus/ui/profile/ProfilePanel.hpp"
#include "nexus/ui/settings/SettingsWorkspace.hpp"
#include "nexus/ui/models/ModelsWorkspace.hpp"
#include "nexus/ui/plugins/PluginsWorkspace.hpp"
#include "nexus/ui/security/SecurityWorkspace.hpp"
#include "nexus/ui/automation/AutomationWorkspace.hpp"
#include "nexus/ui/agents/AgentsWorkspace.hpp"
#include "nexus/ui/knowledge/KnowledgeWorkspace.hpp"
#include "nexus/ui/media/MediaWorkspace.hpp"
#include "nexus/ui/explorer/WorkspaceExplorer.hpp"
#include "nexus/ui/help/HelpWorkspace.hpp"
#include "nexus/ui/shell/TrayManager.hpp"
#include "nexus/core/diagnostics/UpdateManager.hpp"
#include "nexus/core/voice/VoiceEngine.hpp"
#include "nexus/core/ai/AgentMemoryStore.hpp"
#include "nexus/core/database/BackupManager.hpp"
#include "nexus/ui/widgets/FloatingVoiceWidget.hpp"

#include <QApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QLabel>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>

#include <unordered_map>
#include <algorithm>
#include <iterator>

#include <QGuiApplication>
#include <QScreen>

namespace nexus::app {

using core::commands::Command;
using core::theme::ThemeMode;

namespace {

QWidget* buildPlaceholderPage(const ui::shell::SidebarItem& item) {
    auto* label = new QLabel(
        QString("%1\n\nThis workspace is scaffolded but not yet implemented — "
               "it will be built out in a later phase.")
            .arg(QString::fromStdString(item.label)));
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("font-size: 16px;");
    label->setWordWrap(true);
    return label;
}

} // namespace

MainWindow::MainWindow(std::shared_ptr<core::config::ConfigurationManager> config,
                       std::shared_ptr<core::theme::ThemeManager> theme,
                       std::shared_ptr<core::commands::CommandRegistry> commands,
                       std::shared_ptr<core::notifications::NotificationCenter> notifications,
                       std::shared_ptr<core::i18n::LocalizationManager> localization,
                       std::shared_ptr<core::profile::ProfileManager> profile,
                       std::shared_ptr<core::chat::ConversationStore> chatStore,
                       std::shared_ptr<core::ai::AIEngine> aiEngine,
                       std::shared_ptr<core::plugins::PluginManager> pluginManager,
                       std::shared_ptr<core::security::SecurityPolicyManager> securityManager,
                       std::shared_ptr<core::automation::WorkflowEngine> workflowEngine,
                       std::shared_ptr<core::voice::VoiceEngine> voiceEngine,
                       std::shared_ptr<core::ai::AgentMemoryStore> memoryStore,
                       std::shared_ptr<core::security::PermissionManager> permissionManager,
                       std::shared_ptr<core::config::RenderingOptimizer> renderingOptimizer,
                       std::shared_ptr<core::database::BackupManager> backupManager,
                       QWidget* parent)
    : QMainWindow(parent),
      config_(std::move(config)),
      theme_(std::move(theme)),
      commands_(std::move(commands)),
      notifications_(std::move(notifications)),
      localization_(std::move(localization)),
      profile_(std::move(profile)),
      chatStore_(std::move(chatStore)),
      aiEngine_(std::move(aiEngine)),
      pluginManager_(std::move(pluginManager)),
      securityManager_(std::move(securityManager)),
      workflowEngine_(std::move(workflowEngine)),
      voiceEngine_(std::move(voiceEngine)),
      memoryStore_(std::move(memoryStore)),
      permissionManager_(std::move(permissionManager)),
      renderingOptimizer_(std::move(renderingOptimizer)),
      backupManager_(std::move(backupManager)),
      windowStateStore_(std::make_unique<ui::shell::WindowStateStore>(config_)) {
    buildUi();
    registerShellCommands();

    connect(theme_.get(), &core::theme::ThemeManager::themeChanged, this,
           &MainWindow::applyThemeStylesheet);
    connect(theme_.get(), &core::theme::ThemeManager::fontScaleChanged, this,
           [this](double) { applyThemeStylesheet(theme_->resolvedMode()); });
    applyThemeStylesheet(theme_->resolvedMode());

    windowStateStore_->restore(*this);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    const auto appName = config_->get<std::string>("app.name", "NexusAI");
    setWindowTitle(QString::fromStdString(appName));
    setMinimumSize(1024, 640);

#ifndef Q_OS_MACOS
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint);
#endif

    headerBar_ = new ui::shell::HeaderBar(this);
    setMenuWidget(headerBar_);

    sidebar_ = new ui::shell::Sidebar(this);
    sidebar_->setItems(ui::shell::defaultSidebarItems());

    auto* sidebarDock = new QDockWidget(tr("Navigation"), this);
    sidebarDock->setObjectName("navigationDock");
    sidebarDock->setWidget(sidebar_);
    sidebarDock->setMinimumWidth(200);
    sidebarDock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    sidebarDock->setTitleBarWidget(new QWidget(sidebarDock));
    addDockWidget(Qt::LeftDockWidgetArea, sidebarDock);

    centralStack_ = new QStackedWidget(this);
    centralStack_->setObjectName("centralArea");

    centralTabWidget_ = new QTabWidget(this);
    centralTabWidget_->setObjectName("centralTabWorkspace");
    centralTabWidget_->setTabsClosable(true);
    centralTabWidget_->setMovable(true);
    centralTabWidget_->setUsesScrollButtons(true);
    centralTabWidget_->setStyleSheet(
        "QTabWidget::pane { border: none; background: #071325; }"
        "QTabBar::tab { background: #040914; color: #94A3B8; padding: 6px 14px; border: 1px solid rgba(255, 255, 255, 0.06); border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; font-size: 12px; font-family: 'Inter', sans-serif; }"
        "QTabBar::tab:selected { background: #071325; color: #00F0FF; border-bottom: 2px solid #00F0FF; font-weight: 600; }"
        "QTabBar::tab:hover:!selected { background: rgba(0, 240, 255, 0.08); color: #E2E8F0; }"
    );

    connect(centralTabWidget_, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (centralTabWidget_->count() > 1) {
            centralTabWidget_->removeTab(index);
        }
    });

    connect(centralTabWidget_, &QTabWidget::currentChanged, this, [this](int index) {
        if (index >= 0) {
            QWidget* currentWidget = centralTabWidget_->widget(index);
            const QString itemId = currentWidget->property("workspaceId").toString();
            if (!itemId.isEmpty()) {
                sidebar_->selectItem(itemId);
                for (const auto& item : ui::shell::defaultSidebarItems()) {
                    if (QString::fromStdString(item.id) == itemId) {
                        statusBar_->setActiveWorkspace(QString::fromStdString(item.label));
                        break;
                    }
                }
            }
        }
    });

    for (const auto& item : ui::shell::defaultSidebarItems()) {
        QWidget* pageWidget = nullptr;
        if (item.id == "dashboard") {
            auto* dashboard = new ui::shell::DashboardPage(config_, theme_, commands_, this);
            connect(dashboard, &ui::shell::DashboardPage::navigateRequested, this,
                   &MainWindow::navigateTo);
            pageWidget = dashboard;
        } else if (item.id == "ai-chat") {
            pageWidget = new ui::chat::ChatWorkspace(chatStore_, aiEngine_, this);
        } else if (item.id == "terminal") {
            pageWidget = new ui::terminal::TerminalWorkspace(config_, this);
        } else if (item.id == "developer-tools") {
            pageWidget = new ui::devtools::DevToolsWorkspace(config_, commands_, nullptr, pluginManager_, this);
        } else if (item.id == "logs") {
            pageWidget = new ui::shell::LogsPanel(config_, this);
        } else if (item.id == "settings") {
            auto* settingsPage =
                new ui::settings::SettingsWorkspace(theme_, localization_, notifications_, aiEngine_, config_,
                                                    backupManager_, this);
            connect(settingsPage, &ui::settings::SettingsWorkspace::openProfilePanelRequested,
                   this, [this]() { panelManager_->togglePanel("profile"); });
            pageWidget = settingsPage;
        } else if (item.id == "models") {
            pageWidget = new ui::models::ModelsWorkspace(aiEngine_, this);
        } else if (item.id == "plugins" || item.id == "extensions") {
            pageWidget = new ui::plugins::PluginsWorkspace(pluginManager_, this);
        } else if (item.id == "security") {
            pageWidget = new ui::security::SecurityWorkspace(securityManager_, permissionManager_, this);
        } else if (item.id == "automation") {
            pageWidget = new ui::automation::AutomationWorkspace(workflowEngine_, this);
        } else if (item.id == "agents") {
            pageWidget = new ui::agents::AgentsWorkspace(aiEngine_, memoryStore_, this);
        } else if (item.id == "knowledge-base" || item.id == "documents" || item.id == "memory") {
            pageWidget = new ui::knowledge::KnowledgeWorkspace(this);
        } else if (item.id == "vision" || item.id == "voice") {
            pageWidget = new ui::media::MediaWorkspace(this);
        } else if (item.id == "workspace" || item.id == "history") {
            pageWidget = new ui::explorer::WorkspaceExplorer(this);
        } else if (item.id == "help") {
            pageWidget = new ui::help::HelpWorkspace(this);
        } else {
            pageWidget = buildPlaceholderPage(item);
        }

        pageWidget->setProperty("workspaceId", QString::fromStdString(item.id));
        pageWidget->setProperty("workspaceLabel", QString::fromStdString(item.label));
        centralStack_->addWidget(pageWidget);
        pageOrder_.push_back(QString::fromStdString(item.id));
    }

    setCentralWidget(centralTabWidget_);

    auto* appStatusBar = new ui::shell::AppStatusBar(this);
    setStatusBar(appStatusBar);
    statusBar_ = appStatusBar;
    statusBar_->setCommandCount(static_cast<int>(commands_->all().size()));

    if (permissionManager_) {
        connect(permissionManager_.get(), &core::security::PermissionManager::activePermissionStatusChanged,
                this, [this](const QString& agentId, core::security::PermissionScope scope, bool active) {
                    statusBar_->setActivePermissionStatus(agentId, core::security::PermissionManager::scopeToDisplayName(scope), active);
                });
    }

    if (renderingOptimizer_) {
        statusBar_->setPerformanceModeActive(renderingOptimizer_->isPerformanceModeActive());
        connect(renderingOptimizer_.get(), &core::config::RenderingOptimizer::performanceModeChanged,
                statusBar_, &ui::shell::AppStatusBar::setPerformanceModeActive);
    }

    commandPalette_ = new ui::shell::CommandPalette(*commands_, this);

    connect(sidebar_, &ui::shell::Sidebar::itemActivated, this, &MainWindow::navigateTo);
    connect(headerBar_, &ui::shell::HeaderBar::searchActivated, commandPalette_,
           &ui::shell::CommandPalette::openPalette);
    connect(headerBar_, &ui::shell::HeaderBar::settingsRequested, this,
           [this]() { navigateTo("settings"); });
    connect(headerBar_, &ui::shell::HeaderBar::notificationsRequested, this,
           [this]() { panelManager_->togglePanel("notifications"); });
    connect(headerBar_, &ui::shell::HeaderBar::profileRequested, this,
           [this]() { panelManager_->togglePanel("profile"); });

    auto* paletteShortcut = new QShortcut(QKeySequence("Ctrl+Shift+P"), this);
    connect(paletteShortcut, &QShortcut::activated, commandPalette_,
           &ui::shell::CommandPalette::openPalette);

    updateManager_ = std::make_shared<core::diagnostics::UpdateManager>("0.1.0", this);
    trayManager_ = std::make_unique<ui::shell::TrayManager>(*this, config_, notifications_, updateManager_, this);

    panelManager_ = std::make_unique<ui::docking::PanelManager>(*this, config_);
    registerShellPanels();

    toastOverlay_ = new ui::notifications::ToastOverlay(notifications_, centralTabWidget_);

    auto* voiceWidget = new ui::widgets::FloatingVoiceWidget(aiEngine_, voiceEngine_, nullptr);
    floatingVoiceWidget_ = voiceWidget;
    if (auto* screen = QGuiApplication::primaryScreen()) {
        const QRect geom = screen->availableGeometry();
        voiceWidget->move(geom.right() - 280, geom.top() + 40);
    } else {
        voiceWidget->move(1000, 40);
    }
    voiceWidget->show();

    connect(voiceWidget, &ui::widgets::FloatingVoiceWidget::openMainWindowRequested, this, [this]() {
        showNormal();
        activateWindow();
        raise();
    });

    navigateTo("dashboard");
}

void MainWindow::registerShellPanels() {
    panelManager_->registerPanel(ui::docking::PanelDescriptor{
        .id = "logs",
        .title = tr("Logs"),
        .defaultArea = Qt::BottomDockWidgetArea,
        .factory = [this]() -> QWidget* { return new ui::shell::LogsPanel(config_); },
    });

    panelManager_->registerPanel(ui::docking::PanelDescriptor{
        .id = "recent-commands",
        .title = tr("Recent Commands"),
        .defaultArea = Qt::BottomDockWidgetArea,
        .factory = [this]() -> QWidget* {
            return new ui::shell::RecentCommandsPanel(commands_);
        },
    });

    panelManager_->registerPanel(ui::docking::PanelDescriptor{
        .id = "notifications",
        .title = tr("Notifications"),
        .defaultArea = Qt::RightDockWidgetArea,
        .factory = [this]() -> QWidget* {
            return new ui::notifications::NotificationHistoryPanel(notifications_, localization_);
        },
    });

    panelManager_->registerPanel(ui::docking::PanelDescriptor{
        .id = "profile",
        .title = tr("Profile"),
        .defaultArea = Qt::RightDockWidgetArea,
        .factory = [this]() -> QWidget* {
            auto* panel = new ui::profile::ProfilePanel(profile_, commands_);
            connect(panel, &ui::profile::ProfilePanel::navigateRequested, this,
                   &MainWindow::navigateTo);
            connect(panel, &ui::profile::ProfilePanel::saveCurrentAsWorkspaceProfileRequested,
                   this, &MainWindow::saveCurrentAsWorkspaceProfile);
            connect(panel, &ui::profile::ProfilePanel::loadWorkspaceProfileRequested, this,
                   &MainWindow::loadWorkspaceProfile);
            return panel;
        },
    });

    // Show all once so the dockable ones exist to be tabified, then hide —
    // the user opens them on demand via the command palette or header.
    panelManager_->showPanel("logs");
    panelManager_->showPanel("recent-commands");
    panelManager_->tabifyPanels("logs", "recent-commands");
    panelManager_->showPanel("notifications");
    panelManager_->hidePanel("notifications");
    panelManager_->showPanel("profile");
    panelManager_->hidePanel("profile");
}

void MainWindow::saveCurrentAsWorkspaceProfile(const QString& name) {
    const QString layoutName = name + "__layout";
    panelManager_->saveLayout(layoutName.toStdString());

    core::profile::WorkspaceProfileData profileData;
    profileData.name = name.toStdString();
    profileData.layoutName = layoutName.toStdString();
    profileData.themeMode = core::theme::themeModeToString(theme_->mode());
    profileData.fontScale = theme_->fontScale();
    profileData.locale = localization_->currentLocale().toStdString();
    profile_->saveWorkspaceProfile(profileData);

    notifications_->notify(core::notifications::NotificationLevel::Success,
                           "Workspace profile saved",
                           ("Saved current theme, font size, language, and layout as \"" +
                            name + "\".")
                               .toStdString());
}

void MainWindow::loadWorkspaceProfile(const QString& name) {
    auto profileData = profile_->loadWorkspaceProfile(name);
    if (!profileData.has_value()) {
        notifications_->notify(core::notifications::NotificationLevel::Warning,
                               "Workspace profile not found",
                               ("No workspace profile named \"" + name + "\".").toStdString());
        return;
    }

    theme_->applyTheme(core::theme::themeModeFromString(profileData->themeMode));
    theme_->setFontScale(profileData->fontScale);
    localization_->setLocale(QString::fromStdString(profileData->locale));
    const bool layoutRestored = panelManager_->loadLayout(profileData->layoutName);

    notifications_->notify(
        core::notifications::NotificationLevel::Success, "Workspace profile loaded",
        ("Applied theme, font size, and language from \"" + name + "\"." +
         (layoutRestored ? "" : " (its saved layout could not be restored)"))
            .toStdString());
}

void MainWindow::navigateTo(const QString& itemId) {
    const auto it = std::find(pageOrder_.begin(), pageOrder_.end(), itemId);
    if (it == pageOrder_.end()) {
        return;
    }
    const int stackIndex = static_cast<int>(std::distance(pageOrder_.begin(), it));
    QWidget* pageWidget = centralStack_->widget(stackIndex);
    if (!pageWidget) {
        return;
    }

    int existingTabIndex = -1;
    for (int i = 0; i < centralTabWidget_->count(); ++i) {
        if (centralTabWidget_->widget(i) == pageWidget) {
            existingTabIndex = i;
            break;
        }
    }

    if (existingTabIndex >= 0) {
        centralTabWidget_->setCurrentIndex(existingTabIndex);
    } else {
        const QString label = pageWidget->property("workspaceLabel").toString();
        const int newIndex = centralTabWidget_->addTab(pageWidget, label.isEmpty() ? itemId : label);
        centralTabWidget_->setCurrentIndex(newIndex);
    }

    sidebar_->selectItem(itemId);

    for (const auto& item : ui::shell::defaultSidebarItems()) {
        if (QString::fromStdString(item.id) == itemId) {
            statusBar_->setActiveWorkspace(QString::fromStdString(item.label));
            break;
        }
    }
}

void MainWindow::applyThemeStylesheet(ThemeMode resolvedMode) {
    qApp->setStyleSheet(
        core::theme::ThemeManager::buildStylesheet(theme_->colors(), theme_->metrics()));

    QString themeName;
    switch (resolvedMode) {
        case ThemeMode::Dark: themeName = "Dark"; break;
        case ThemeMode::HighContrast: themeName = "High Contrast"; break;
        default: themeName = "Light"; break;
    }
    statusBar_->setThemeName(themeName);
}

void MainWindow::registerShellCommands() {
    commands_->registerCommand(Command{
        .id = "view.toggleTheme",
        .title = "Toggle Light/Dark Theme",
        .category = "View",
        .action = [this]() {
            const auto next = (theme_->resolvedMode() == ThemeMode::Dark) ? ThemeMode::Light
                                                                          : ThemeMode::Dark;
            theme_->applyTheme(next);
            notifications_->notify(core::notifications::NotificationLevel::Info, "Theme changed",
                                   next == ThemeMode::Dark ? "Switched to dark theme."
                                                          : "Switched to light theme.");
        },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleFloatingVoiceWidget",
        .title = "Toggle Desktop Floating Voice Overlay",
        .category = "View",
        .action = [this]() {
            if (floatingVoiceWidget_) {
                floatingVoiceWidget_->setVisible(!floatingVoiceWidget_->isVisible());
            }
        },
    });

    auto* voiceShortcut = new QShortcut(QKeySequence("Ctrl+Alt+V"), this);
    connect(voiceShortcut, &QShortcut::activated, this, [this]() {
        if (floatingVoiceWidget_) {
            floatingVoiceWidget_->setVisible(!floatingVoiceWidget_->isVisible());
        }
    });

    commands_->registerCommand(Command{
        .id = "view.toggleSidebar",
        .title = "Toggle Sidebar",
        .category = "View",
        .action = [this]() { sidebar_->toggleCollapsed(); },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleHighContrast",
        .title = "Toggle High Contrast Theme",
        .category = "Accessibility",
        .action = [this]() {
            const auto next = (theme_->resolvedMode() == ThemeMode::HighContrast)
                                 ? ThemeMode::Dark
                                 : ThemeMode::HighContrast;
            theme_->applyTheme(next);
            notifications_->notify(core::notifications::NotificationLevel::Info, "Theme changed",
                                   next == ThemeMode::HighContrast
                                       ? "Switched to high contrast theme."
                                       : "Switched back to dark theme.");
        },
    });

    commands_->registerCommand(Command{
        .id = "accessibility.increaseFontSize",
        .title = "Increase Font Size",
        .category = "Accessibility",
        .action = [this]() { theme_->setFontScale(theme_->fontScale() + 0.1); },
    });

    commands_->registerCommand(Command{
        .id = "accessibility.decreaseFontSize",
        .title = "Decrease Font Size",
        .category = "Accessibility",
        .action = [this]() { theme_->setFontScale(theme_->fontScale() - 0.1); },
    });

    commands_->registerCommand(Command{
        .id = "accessibility.resetFontSize",
        .title = "Reset Font Size",
        .category = "Accessibility",
        .action = [this]() { theme_->setFontScale(1.0); },
    });

    commands_->registerCommand(Command{
        .id = "settings.switchLanguage",
        .title = "Switch Language (English/Español)",
        .category = "Settings",
        .action = [this]() {
            const auto locales = core::i18n::LocalizationManager::availableLocales();
            const auto currentIndex = std::find_if(
                locales.begin(), locales.end(),
                [this](const auto& locale) { return locale.code == localization_->currentLocale(); });
            const auto nextIndex = (currentIndex != locales.end())
                                      ? (std::distance(locales.begin(), currentIndex) + 1) %
                                            static_cast<long>(locales.size())
                                      : 0;
            const auto& next = locales[static_cast<std::size_t>(nextIndex)];
            localization_->setLocale(next.code);
            notifications_->notify(
                core::notifications::NotificationLevel::Info, "Language changed",
                QString("Switched to %1. Restart NexusAI to see the full UI in this language.")
                    .arg(next.displayName)
                    .toStdString());
        },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleLogsPanel",
        .title = "Toggle Logs Panel",
        .category = "View",
        .action = [this]() { panelManager_->togglePanel("logs"); },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleRecentCommandsPanel",
        .title = "Toggle Recent Commands Panel",
        .category = "View",
        .action = [this]() { panelManager_->togglePanel("recent-commands"); },
    });

    commands_->registerCommand(Command{
        .id = "workspace.saveLayoutAsDefault",
        .title = "Save Current Layout as Default",
        .category = "Workspace",
        .action = [this]() {
            panelManager_->saveLayout("default");
            notifications_->notify(core::notifications::NotificationLevel::Success,
                                   "Layout saved", "Saved current layout as \"default\".");
        },
    });

    commands_->registerCommand(Command{
        .id = "workspace.restoreDefaultLayout",
        .title = "Restore Default Layout",
        .category = "Workspace",
        .action = [this]() {
            const bool restored = panelManager_->loadLayout("default");
            if (restored) {
                notifications_->notify(core::notifications::NotificationLevel::Success,
                                       "Layout restored", "Restored the \"default\" layout.");
            } else {
                notifications_->notify(core::notifications::NotificationLevel::Warning,
                                       "No layout to restore",
                                       "No \"default\" layout has been saved yet.");
            }
        },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleNotificationsPanel",
        .title = "Toggle Notifications Panel",
        .category = "View",
        .action = [this]() { panelManager_->togglePanel("notifications"); },
    });

    commands_->registerCommand(Command{
        .id = "view.toggleProfilePanel",
        .title = "Toggle Profile Panel",
        .category = "View",
        .action = [this]() { panelManager_->togglePanel("profile"); },
    });

    commands_->registerCommand(Command{
        .id = "notifications.dismissAll",
        .title = "Dismiss All Notifications",
        .category = "Notifications",
        .action = [this]() { notifications_->dismissAll(); },
    });

    commands_->registerCommand(Command{
        .id = "notifications.toggleSilentMode",
        .title = "Toggle Silent Mode",
        .category = "Notifications",
        .action = [this]() { notifications_->setSilentMode(!notifications_->silentMode()); },
    });

    commands_->registerCommand(Command{
        .id = "help.showAbout",
        .title = "About NexusAI",
        .category = "Help",
        .action = [this]() {
            ui::widgets::AboutDialog dialog("NexusAI", "0.1.0", this);
            dialog.exec();
        },
    });

    for (const auto& item : ui::shell::defaultSidebarItems()) {
        const auto id = item.id;
        const auto label = item.label;
        commands_->registerCommand(Command{
            .id = "navigate." + id,
            .title = "Open " + label,
            .category = "Navigate",
            .action = [this, id]() { navigateTo(QString::fromStdString(id)); },
        });
    }

    statusBar_->setCommandCount(static_cast<int>(commands_->all().size()));
}

void MainWindow::closeEvent(QCloseEvent* event) {
    const bool minimizeToTray = config_->get<bool>("app.minimize_to_tray_on_close", true);
    if (trayManager_ && !trayManager_->isAppQuitting() && minimizeToTray) {
        event->ignore();
        if (voiceEngine_) {
            voiceEngine_->unloadModelsToSaveMemory();
        }
        hide();
        const bool shownNotice = config_->get<bool>("app.shown_tray_close_notice", false);
        if (!shownNotice) {
            config_->set<bool>("app.shown_tray_close_notice", true);
            config_->save();
            trayManager_->showNotification(tr("NexusAI Desktop"),
                                           tr("NexusAI is still running in the background. Click the tray icon to re-open."));
        }
        return;
    }

    if (windowStateStore_) {
        windowStateStore_->save(*this);
    }
    QMainWindow::closeEvent(event);
}

} // namespace nexus::app
