#include "nexus/ui/settings/SettingsWorkspace.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"
#include "nexus/core/theme/ThemeManager.hpp"
#include "nexus/core/diagnostics/AutoStartManager.hpp"
#include "nexus/core/diagnostics/SystemInfo.hpp"
#include "nexus/ui/widgets/AboutDialog.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include "nexus/core/diagnostics/CrashHandler.hpp"
#include "nexus/core/database/BackupManager.hpp"
#include "nexus/core/database/DatabaseManager.hpp"
#include <algorithm>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QUrl>
#include <QVBoxLayout>
#include <QDateTime>

namespace nexus::ui::settings {

using core::theme::ThemeMode;

namespace {

int themeModeToComboIndex(ThemeMode mode) {
    switch (mode) {
        case ThemeMode::Light: return 0;
        case ThemeMode::Dark: return 1;
        case ThemeMode::Auto: return 2;
        case ThemeMode::HighContrast: return 3;
    }
    return 1;
}

ThemeMode comboIndexToThemeMode(int index) {
    switch (index) {
        case 0: return ThemeMode::Light;
        case 1: return ThemeMode::Dark;
        case 2: return ThemeMode::Auto;
        case 3: return ThemeMode::HighContrast;
        default: return ThemeMode::Dark;
    }
}

} // namespace

SettingsWorkspace::SettingsWorkspace(std::shared_ptr<core::theme::ThemeManager> theme,
                                     std::shared_ptr<core::i18n::LocalizationManager> localization,
                                     std::shared_ptr<core::notifications::NotificationCenter> notifications,
                                     std::shared_ptr<core::ai::AIEngine> aiEngine,
                                     std::shared_ptr<core::config::ConfigurationManager> config,
                                     std::shared_ptr<core::database::BackupManager> backupManager,
                                     QWidget* parent)
    : QWidget(parent),
      theme_(std::move(theme)),
      localization_(std::move(localization)),
      notifications_(std::move(notifications)),
      aiEngine_(std::move(aiEngine)),
      config_(std::move(config)),
      backupManager_(std::move(backupManager)) {
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget(scrollArea);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Settings & System Preferences Workspace"),
        tr("Configure UI themes, font scaling, AI provider credentials, language localizations, and system notifications."),
        this);
    layout->addWidget(headerWidget);

    searchBox_ = new QLineEdit(content);
    searchBox_->setPlaceholderText(tr("Search settings…"));
    searchBox_->setAccessibleName(tr("Search settings"));
    layout->addWidget(searchBox_);

    appearanceGroup_ = buildAppearanceSection();
    aiProvidersGroup_ = buildAiProvidersSection();
    languageGroup_ = buildLanguageSection();
    notificationsGroup_ = buildNotificationsSection();
    systemGroup_ = buildSystemSection();
    profileGroup_ = buildProfileSection();
    diagnosticsGroup_ = buildDiagnosticsSection();
    backupGroup_ = buildBackupSection();

    layout->addWidget(appearanceGroup_);
    layout->addWidget(aiProvidersGroup_);
    layout->addWidget(languageGroup_);
    layout->addWidget(notificationsGroup_);
    layout->addWidget(systemGroup_);
    layout->addWidget(profileGroup_);
    layout->addWidget(diagnosticsGroup_);
    layout->addWidget(backupGroup_);
    layout->addStretch(1);

    scrollArea->setWidget(content);
    outerLayout->addWidget(scrollArea);

    connect(searchBox_, &QLineEdit::textChanged, this, &SettingsWorkspace::onSearchChanged);
    connect(theme_.get(), &core::theme::ThemeManager::themeChanged, this,
           &SettingsWorkspace::syncFromTheme);
    connect(theme_.get(), &core::theme::ThemeManager::fontScaleChanged, this,
           &SettingsWorkspace::syncFontScale);
    connect(localization_.get(), &core::i18n::LocalizationManager::localeChanged, this,
           &SettingsWorkspace::syncFromLocale);
}

QGroupBox* SettingsWorkspace::buildAppearanceSection() {
    auto* group = new QGroupBox(tr("Appearance"), this);
    auto* layout = new QVBoxLayout(group);

    auto* themeRow = new QHBoxLayout();
    themeRow->addWidget(new QLabel(tr("Theme:"), group));
    themeCombo_ = new QComboBox(group);
    themeCombo_->addItems({tr("Light"), tr("Dark"), tr("Auto"), tr("High Contrast")});
    themeCombo_->setCurrentIndex(themeModeToComboIndex(theme_->mode()));
    themeRow->addWidget(themeCombo_, 1);
    layout->addLayout(themeRow);

    auto* fontRow = new QHBoxLayout();
    fontRow->addWidget(new QLabel(tr("Font Size:"), group));
    fontScaleSlider_ = new QSlider(Qt::Horizontal, group);
    fontScaleSlider_->setRange(80, 160);
    fontScaleSlider_->setValue(static_cast<int>(theme_->fontScale() * 100));
    fontScaleValueLabel_ = new QLabel(QString::number(theme_->fontScale(), 'f', 1) + "x", group);
    fontRow->addWidget(fontScaleSlider_, 1);
    fontRow->addWidget(fontScaleValueLabel_);
    layout->addLayout(fontRow);

    auto* perfRow = new QHBoxLayout();
    perfRow->addWidget(new QLabel(tr("Performance Mode:"), group));
    auto* perfCombo = new QComboBox(group);
    perfCombo->addItems({tr("Auto-detect Hardware"), tr("High Quality (Full Effects)"), tr("Performance Mode (Low-End GPU)")});
    const std::string perfVal = config_ ? config_->get<std::string>("app.performance_mode", "auto") : "auto";
    if (perfVal == "performance") perfCombo->setCurrentIndex(2);
    else if (perfVal == "high_quality") perfCombo->setCurrentIndex(1);
    else perfCombo->setCurrentIndex(0);

    connect(perfCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        if (!config_) return;
        std::string mode = "auto";
        if (index == 1) mode = "high_quality";
        else if (index == 2) mode = "performance";
        config_->set<std::string>("app.performance_mode", mode);
        config_->save();
    });
    perfRow->addWidget(perfCombo, 1);
    layout->addLayout(perfRow);

    const bool reduceMotion = config_ ? config_->get<bool>("ui.reduce_motion", false) : false;
    auto* reduceMotionCb = new QCheckBox(tr("Reduce Animations & Transitions (High FPS / Low-end CPU)"), group);
    reduceMotionCb->setChecked(reduceMotion);
    connect(reduceMotionCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("ui.reduce_motion", checked);
            config_->save();
        }
    });
    layout->addWidget(reduceMotionCb);

    connect(themeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
           &SettingsWorkspace::onThemeComboChanged);
    connect(fontScaleSlider_, &QSlider::valueChanged, this,
           &SettingsWorkspace::onFontScaleSliderChanged);

    return group;
}

QGroupBox* SettingsWorkspace::buildLanguageSection() {
    auto* group = new QGroupBox(tr("Language"), this);
    auto* layout = new QVBoxLayout(group);

    auto* row = new QHBoxLayout();
    row->addWidget(new QLabel(tr("Language:"), group));
    languageCombo_ = new QComboBox(group);
    const auto locales = core::i18n::LocalizationManager::availableLocales();
    int currentIndex = 0;
    for (std::size_t i = 0; i < locales.size(); ++i) {
        languageCombo_->addItem(locales[i].displayName);
        if (locales[i].code == localization_->currentLocale()) {
            currentIndex = static_cast<int>(i);
        }
    }
    languageCombo_->setCurrentIndex(currentIndex);
    row->addWidget(languageCombo_, 1);
    layout->addLayout(row);

    auto* note = new QLabel(
        tr("Changing language takes full effect after restarting NexusAI."), group);
    note->setStyleSheet("color: palette(mid); font-size: 11px;");
    note->setWordWrap(true);
    layout->addWidget(note);

    connect(languageCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
           &SettingsWorkspace::onLanguageComboChanged);

    return group;
}

QGroupBox* SettingsWorkspace::buildNotificationsSection() {
    auto* group = new QGroupBox(tr("Notifications"), this);
    auto* layout = new QVBoxLayout(group);

    silentModeCheckbox_ = new QCheckBox(tr("Silent mode (log notifications, don't show toasts)"),
                                        group);
    silentModeCheckbox_->setChecked(notifications_->silentMode());
    layout->addWidget(silentModeCheckbox_);

    connect(silentModeCheckbox_, &QCheckBox::toggled, this,
           &SettingsWorkspace::onSilentModeToggled);

    return group;
}

QGroupBox* SettingsWorkspace::buildSystemSection() {
    auto* group = new QGroupBox(tr("System Integration & Offline Mode"), this);
    auto* layout = new QVBoxLayout(group);

    const bool workOffline = config_ ? config_->get<bool>("network.work_offline", false) : false;
    auto* offlineCb = new QCheckBox(tr("Work Offline (disable outbound remote API calls and update checks)"), group);
    offlineCb->setChecked(workOffline);
    connect(offlineCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("network.work_offline", checked);
            config_->save();
        }
    });
    layout->addWidget(offlineCb);

    const bool autostart = core::diagnostics::AutoStartManager::isAutoStartEnabled();
    auto* autostartCb = new QCheckBox(tr("Launch NexusAI at system startup"), group);
    autostartCb->setChecked(autostart);
    connect(autostartCb, &QCheckBox::toggled, this, [this](bool checked) {
        core::diagnostics::AutoStartManager::setAutoStartEnabled(checked);
        if (config_) {
            config_->set<bool>("app.autostart", checked);
            config_->save();
        }
    });
    layout->addWidget(autostartCb);

    const bool minimizeToTray = config_ ? config_->get<bool>("app.minimize_to_tray_on_close", true) : true;
    auto* trayCloseCb = new QCheckBox(tr("Minimize to system tray on window close"), group);
    trayCloseCb->setChecked(minimizeToTray);
    connect(trayCloseCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("app.minimize_to_tray_on_close", checked);
            config_->save();
        }
    });
    layout->addWidget(trayCloseCb);

    auto* notifyTitle = new QLabel(tr("Native OS Notifications:"), group);
    notifyTitle->setStyleSheet("font-weight: 600; margin-top: 8px;");
    layout->addWidget(notifyTitle);

    const bool notifyTasks = config_ ? config_->get<bool>("notifications.notify_tasks", true) : true;
    auto* taskNotifyCb = new QCheckBox(tr("Notify when background tasks / agent workflows complete"), group);
    taskNotifyCb->setChecked(notifyTasks);
    connect(taskNotifyCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("notifications.notify_tasks", checked);
            config_->save();
        }
    });
    layout->addWidget(taskNotifyCb);

    const bool notifyUpdates = config_ ? config_->get<bool>("notifications.notify_updates", true) : true;
    auto* updateNotifyCb = new QCheckBox(tr("Notify when app updates are available"), group);
    updateNotifyCb->setChecked(notifyUpdates);
    connect(updateNotifyCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("notifications.notify_updates", checked);
            config_->save();
        }
    });
    layout->addWidget(updateNotifyCb);

    const bool notifyErrors = config_ ? config_->get<bool>("notifications.notify_errors", true) : true;
    auto* errorNotifyCb = new QCheckBox(tr("Notify on critical system errors"), group);
    errorNotifyCb->setChecked(notifyErrors);
    connect(errorNotifyCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (config_) {
            config_->set<bool>("notifications.notify_errors", checked);
            config_->save();
        }
    });
    layout->addWidget(errorNotifyCb);

    return group;
}

QGroupBox* SettingsWorkspace::buildProfileSection() {
    auto* group = new QGroupBox(tr("Profile"), this);
    auto* layout = new QVBoxLayout(group);
    layout->addWidget(new QLabel(
        tr("Display name, avatar, and workspace profiles live in the Profile panel."), group));
    auto* openButton = new QPushButton(tr("Open Profile Panel"), group);
    layout->addWidget(openButton);

    connect(openButton, &QPushButton::clicked, this,
           &SettingsWorkspace::openProfilePanelRequested);

    return group;
}

QGroupBox* SettingsWorkspace::buildDiagnosticsSection() {
    auto* group = new QGroupBox(tr("Diagnostics"), this);
    auto* layout = new QVBoxLayout(group);

    const auto info = core::diagnostics::currentSystemInfo();
    const auto addRow = [&](const QString& label, const QString& value) {
        auto* row = new QLabel(QString("%1: %2").arg(label, value), group);
        layout->addWidget(row);
    };
    addRow(tr("Operating System"), info.osName);
    addRow(tr("Kernel"), QString("%1 %2").arg(info.kernelType, info.kernelVersion));
    addRow(tr("CPU Architecture"), info.cpuArchitecture);
    addRow(tr("Build ABI"), info.buildAbi);
    addRow(tr("Qt Version"), info.qtVersion);
    addRow(tr("Compiler"), info.compilerInfo);

    auto* note = new QLabel(
        tr("Live process resource usage (memory, threads, CPU time) is in Developer Tools → "
           "Performance."),
        group);
    note->setStyleSheet("color: palette(mid); font-size: 11px;");
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* diagButton = new QPushButton(tr("Export Diagnostic Bundle…"), group);
    layout->addWidget(diagButton);
    connect(diagButton, &QPushButton::clicked, this, [this]() {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Select Export Destination"));
        if (!dir.isEmpty()) {
            const QString report = core::diagnostics::CrashHandler::exportDiagnosticReport(dir.toStdString());
            QMessageBox::information(this, tr("Diagnostic Report Exported"),
                                     tr("Diagnostic report successfully saved to:\n%1").arg(report));
        }
    });

    auto* aboutButton = new QPushButton(tr("About NexusAI & Licenses"), group);
    layout->addWidget(aboutButton);
    connect(aboutButton, &QPushButton::clicked, this, [this]() {
        ui::widgets::AboutDialog dialog("NexusAI", "0.1.0", this);
        dialog.exec();
    });

    return group;
}

QGroupBox* SettingsWorkspace::buildBackupSection() {
    auto* group = new QGroupBox(tr("Backup & Restore"), this);
    auto* layout = new QVBoxLayout(group);

    if (!backupManager_) {
        auto* unavailable =
            new QLabel(tr("Backups aren't available in this session."), group);
        unavailable->setWordWrap(true);
        layout->addWidget(unavailable);
        return group;
    }

    auto* note = new QLabel(
        tr("Automatic daily backups are kept locally on this device — nothing is uploaded "
           "anywhere. You can also back up on demand or restore an earlier one below, the same "
           "way you'd export/import a database in phpMyAdmin."),
        group);
    note->setWordWrap(true);
    note->setStyleSheet("color: palette(mid); font-size: 11px;");
    layout->addWidget(note);

    backupTable_ = new QTableWidget(0, 2, group);
    backupTable_->setHorizontalHeaderLabels({tr("Created"), tr("Size")});
    backupTable_->horizontalHeader()->setStretchLastSection(true);
    backupTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    backupTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    backupTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    backupTable_->verticalHeader()->setVisible(false);
    layout->addWidget(backupTable_);

    auto* buttonRow = new QHBoxLayout();

    auto* backupNowButton = new QPushButton(tr("Back Up Now"), group);
    buttonRow->addWidget(backupNowButton);
    connect(backupNowButton, &QPushButton::clicked, this, [this]() {
        try {
            backupManager_->runBackupNow();
            refreshBackupTable();
            if (notifications_) {
                notifications_->notify(core::notifications::NotificationLevel::Info,
                                      tr("Backup Created").toStdString(),
                                      tr("A new backup was saved to %1.")
                                          .arg(QString::fromStdString(backupManager_->backupDirectory().string()))
                                          .toStdString());
            }
        } catch (const std::exception& ex) {
            QMessageBox::warning(this, tr("Backup Failed"), QString::fromStdString(ex.what()));
        }
    });

    auto* restoreButton = new QPushButton(tr("Restore Selected…"), group);
    buttonRow->addWidget(restoreButton);
    connect(restoreButton, &QPushButton::clicked, this, [this]() {
        if (!backupTable_) return;
        const auto selected = backupTable_->selectionModel() ? backupTable_->selectionModel()->selectedRows()
                                                              : QModelIndexList{};
        if (selected.isEmpty()) {
            QMessageBox::information(this, tr("No Backup Selected"),
                                     tr("Select a backup from the list first."));
            return;
        }

        const int row = selected.first().row();
        auto* dateItem = backupTable_->item(row, 0);
        if (!dateItem) return;
        // Match by filename rather than trusting the row index still lines
        // up with a fresh listBackups() call — a background automatic
        // backup could have landed between populating this table and the
        // click, shifting positions.
        const QString targetFilename = dateItem->data(Qt::UserRole).toString();

        const auto backups = backupManager_->listBackups();
        auto it = std::find_if(backups.begin(), backups.end(), [&](const auto& b) {
            return QString::fromStdString(b.path.filename().string()) == targetFilename;
        });
        if (it == backups.end()) {
            QMessageBox::warning(this, tr("Backup Not Found"),
                                 tr("That backup no longer exists — refreshing the list."));
            refreshBackupTable();
            return;
        }
        const auto& backup = *it;

        const auto confirm = QMessageBox::warning(
            this, tr("Restore This Backup?"),
            tr("This replaces everything currently in the app — chats, reminders, remembered "
               "facts, agent memory — with what's in this backup. A safety copy of the current "
               "state is taken first, but you'll need to restart NexusAI afterward for the "
               "restored data to actually load.\n\nContinue?"),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (confirm != QMessageBox::Yes) return;

        try {
            backupManager_->restoreFromBackup(backup);
            refreshBackupTable();
            QMessageBox::information(
                this, tr("Restore Complete"),
                tr("Restored. Please restart NexusAI now so the restored data takes effect."));
        } catch (const std::exception& ex) {
            QMessageBox::warning(this, tr("Restore Failed"), QString::fromStdString(ex.what()));
        }
    });

    auto* openFolderButton = new QPushButton(tr("Open Backup Folder"), group);
    buttonRow->addWidget(openFolderButton);
    connect(openFolderButton, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(
            QUrl::fromLocalFile(QString::fromStdString(backupManager_->backupDirectory().string())));
    });

    layout->addLayout(buttonRow);

    refreshBackupTable();

    return group;
}

void SettingsWorkspace::refreshBackupTable() {
    if (!backupTable_ || !backupManager_) return;

    const auto backups = backupManager_->listBackups();
    backupTable_->setRowCount(static_cast<int>(backups.size()));

    for (std::size_t i = 0; i < backups.size(); ++i) {
        const auto& backup = backups[i];
        const auto createdAt =
            QDateTime::fromMSecsSinceEpoch(backup.createdAtEpochMs).toLocalTime();

        auto* dateItem = new QTableWidgetItem(createdAt.toString("yyyy-MM-dd hh:mm:ss"));
        dateItem->setData(Qt::UserRole, QString::fromStdString(backup.path.filename().string()));
        backupTable_->setItem(static_cast<int>(i), 0, dateItem);

        const double sizeMb = static_cast<double>(backup.sizeBytes) / (1024.0 * 1024.0);
        auto* sizeItem = new QTableWidgetItem(QString::number(sizeMb, 'f', 2) + " MB");
        backupTable_->setItem(static_cast<int>(i), 1, sizeItem);
    }
}

QGroupBox* SettingsWorkspace::buildAiProvidersSection() {
    auto* group = new QGroupBox(tr("AI Model Providers & API Keys"), this);
    auto* layout = new QVBoxLayout(group);

    const auto addKeyRow = [&](const QString& labelText, const char* envVar, const std::string& configKey, const QString& placeholder) -> QLineEdit* {
        auto* row = new QHBoxLayout();
        row->addWidget(new QLabel(labelText + ":", group), 0);
        auto* edit = new QLineEdit(group);
        edit->setEchoMode(QLineEdit::PasswordEchoOnEdit);
        edit->setPlaceholderText(placeholder);
        
        std::string initialVal;
        if (config_ && config_->contains(configKey)) {
            initialVal = config_->get<std::string>(configKey, "");
        }
        if (initialVal.empty()) {
            const char* currentEnv = std::getenv(envVar);
            if (currentEnv) initialVal = currentEnv;
        }

        if (!initialVal.empty()) {
            edit->setText(QString::fromStdString(initialVal));
        }
        row->addWidget(edit, 1);
        layout->addLayout(row);
        return edit;
    };

    auto* geminiEdit = addKeyRow(tr("Google Gemini API Key"), "GEMINI_API_KEY", "ai.gemini_key", tr("AIzaSy..."));
    auto* deepseekEdit = addKeyRow(tr("DeepSeek API Key"), "DEEPSEEK_API_KEY", "ai.deepseek_key", tr("sk-..."));
    auto* groqEdit = addKeyRow(tr("Groq API Key"), "GROQ_API_KEY", "ai.groq_key", tr("gsk_..."));
    auto* openaiEdit = addKeyRow(tr("OpenAI API Key"), "OPENAI_API_KEY", "ai.openai_key", tr("sk-proj-..."));
    auto* ollamaEdit = addKeyRow(tr("Ollama Endpoint URL"), "OLLAMA_HOST", "ai.ollama_host", tr("http://localhost:11434"));

    auto* saveButton = new QPushButton(tr("Save & Apply API Keys"), group);
    saveButton->setCursor(Qt::PointingHandCursor);
    layout->addWidget(saveButton);

    connect(saveButton, &QPushButton::clicked, this, [this, geminiEdit, deepseekEdit, groqEdit, openaiEdit, ollamaEdit]() {
        const std::string gemini = geminiEdit->text().trimmed().toStdString();
        const std::string deepseek = deepseekEdit->text().trimmed().toStdString();
        const std::string groq = groqEdit->text().trimmed().toStdString();
        const std::string openai = openaiEdit->text().trimmed().toStdString();
        const std::string ollama = ollamaEdit->text().trimmed().toStdString();

        qputenv("GEMINI_API_KEY", gemini.c_str());
        qputenv("DEEPSEEK_API_KEY", deepseek.c_str());
        qputenv("GROQ_API_KEY", groq.c_str());
        qputenv("OPENAI_API_KEY", openai.c_str());
        if (!ollama.empty()) {
            qputenv("OLLAMA_HOST", ollama.c_str());
        }

        if (config_) {
            config_->set("ai.gemini_key", gemini);
            config_->set("ai.deepseek_key", deepseek);
            config_->set("ai.groq_key", groq);
            config_->set("ai.openai_key", openai);
            config_->set("ai.ollama_host", ollama);
            config_->save();
        }

        if (notifications_) {
            notifications_->notify(core::notifications::NotificationLevel::Info,
                                  tr("AI Settings Persisted").toStdString(),
                                  tr("API keys saved securely to config.json and active in memory.").toStdString());
        }
    });

    return group;
}

void SettingsWorkspace::onSearchChanged(const QString& text) {
    applyFilter(text);
}

void SettingsWorkspace::applyFilter(const QString& query) {
    const QString needle = query.trimmed().toLower();
    for (auto* group : {appearanceGroup_, aiProvidersGroup_, languageGroup_, notificationsGroup_, profileGroup_,
                        diagnosticsGroup_, backupGroup_}) {
        if (needle.isEmpty()) {
            group->setVisible(true);
            continue;
        }
        bool matches = group->title().toLower().contains(needle);
        if (!matches) {
            for (auto* label : group->findChildren<QLabel*>()) {
                if (label->text().toLower().contains(needle)) {
                    matches = true;
                    break;
                }
            }
        }
        group->setVisible(matches);
    }
}

void SettingsWorkspace::onThemeComboChanged(int index) {
    if (syncingFromExternalChange_) {
        return;
    }
    theme_->applyTheme(comboIndexToThemeMode(index));
}

void SettingsWorkspace::onFontScaleSliderChanged(int value) {
    fontScaleValueLabel_->setText(QString::number(value / 100.0, 'f', 1) + "x");
    if (syncingFromExternalChange_) {
        return;
    }
    theme_->setFontScale(value / 100.0);
}

void SettingsWorkspace::onLanguageComboChanged(int index) {
    if (syncingFromExternalChange_) {
        return;
    }
    const auto locales = core::i18n::LocalizationManager::availableLocales();
    if (index >= 0 && static_cast<std::size_t>(index) < locales.size()) {
        localization_->setLocale(locales[static_cast<std::size_t>(index)].code);
    }
}

void SettingsWorkspace::onSilentModeToggled(bool checked) {
    if (syncingFromExternalChange_) {
        return;
    }
    notifications_->setSilentMode(checked);
}

void SettingsWorkspace::syncFromTheme(ThemeMode resolvedMode) {
    syncingFromExternalChange_ = true;
    themeCombo_->setCurrentIndex(themeModeToComboIndex(theme_->mode()));
    (void)resolvedMode;
    syncingFromExternalChange_ = false;
}

void SettingsWorkspace::syncFontScale(double scale) {
    syncingFromExternalChange_ = true;
    fontScaleSlider_->setValue(static_cast<int>(scale * 100));
    fontScaleValueLabel_->setText(QString::number(scale, 'f', 1) + "x");
    syncingFromExternalChange_ = false;
}

void SettingsWorkspace::syncFromLocale(const QString& code) {
    syncingFromExternalChange_ = true;
    const auto locales = core::i18n::LocalizationManager::availableLocales();
    for (std::size_t i = 0; i < locales.size(); ++i) {
        if (locales[i].code == code) {
            languageCombo_->setCurrentIndex(static_cast<int>(i));
            break;
        }
    }
    syncingFromExternalChange_ = false;
}

} // namespace nexus::ui::settings
