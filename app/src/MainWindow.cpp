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
    resize(1280, 800);

    headerBar_ = new ui::shell::HeaderBar(this);
    setMenuWidget(headerBar_);

    sidebar_ = new ui::shell::Sidebar(this);
    sidebar_->setItems(ui::shell::defaultSidebarItems());

    auto* sidebarDock = new QDockWidget(tr("Navigation"), this);
    sidebarDock->setObjectName("navigationDock");
    sidebarDock->setWidget(sidebar_);
    sidebarDock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    sidebarDock->setTitleBarWidget(new QWidget(sidebarDock)); // hide title bar; sidebar has its own search
    addDockWidget(Qt::LeftDockWidgetArea, sidebarDock);

    centralStack_ = new QStackedWidget(this);
    centralStack_->setObjectName("centralArea");
    for (const auto& item : ui::shell::defaultSidebarItems()) {
        if (item.id == "dashboard") {
            auto* dashboard = new ui::shell::DashboardPage(config_, theme_, commands_, this);
            connect(dashboard, &ui::shell::DashboardPage::navigateRequested, this,
                   &MainWindow::navigateTo);
            centralStack_->addWidget(dashboard);
        } else if (item.id == "ai-chat") {
            centralStack_->addWidget(new ui::chat::ChatWorkspace(chatStore_, aiEngine_, this));
        } else if (item.id == "terminal") {
            centralStack_->addWidget(new ui::terminal::TerminalWorkspace(config_, this));
        } else if (item.id == "developer-tools") {
            centralStack_->addWidget(new ui::devtools::DevToolsWorkspace(config_, commands_, this));
        } else if (item.id == "settings") {
            auto* settingsPage =
                new ui::settings::SettingsWorkspace(theme_, localization_, notifications_, aiEngine_, config_, this);
            connect(settingsPage, &ui::settings::SettingsWorkspace::openProfilePanelRequested,
                   this, [this]() { panelManager_->togglePanel("profile"); });
            centralStack_->addWidget(settingsPage);
        } else if (item.id == "models") {
            centralStack_->addWidget(new ui::models::ModelsWorkspace(aiEngine_, this));
        } else {
            centralStack_->addWidget(buildPlaceholderPage(item));
        }
        pageOrder_.push_back(QString::fromStdString(item.id));
    }
    setCentralWidget(centralStack_);

    auto* appStatusBar = new ui::shell::AppStatusBar(this);
    setStatusBar(appStatusBar);
    statusBar_ = appStatusBar;
    statusBar_->setCommandCount(static_cast<int>(commands_->all().size()));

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

    panelManager_ = std::make_unique<ui::docking::PanelManager>(*this, config_);
    registerShellPanels();

    toastOverlay_ = new ui::notifications::ToastOverlay(notifications_, centralStack_);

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
    const int index = static_cast<int>(std::distance(pageOrder_.begin(), it));
    centralStack_->setCurrentIndex(index);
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
    windowStateStore_->save(*this);
    QMainWindow::closeEvent(event);
}

} // namespace nexus::app
