#pragma once

#include <QWidget>

#include <memory>

namespace nexus::core::theme {
class ThemeManager;
enum class ThemeMode;
}
namespace nexus::core::i18n {
class LocalizationManager;
}
namespace nexus::core::config {
class ConfigurationManager;
}
namespace nexus::core::notifications {
class NotificationCenter;
}
namespace nexus::core::ai {
class AIEngine;
}
namespace nexus::core::database {
class BackupManager;
struct BackupRecord;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QGroupBox;
class QComboBox;
class QSlider;
class QLabel;
class QCheckBox;
class QTableWidget;
QT_END_NAMESPACE

namespace nexus::ui::settings {

/// The "Settings" workspace: a categorized, searchable home for every
/// real setting this app has, replacing the generic placeholder the
/// "Settings" nav destination used to show. This is not a new settings
/// store — every control here reads/writes the same managers the rest of
/// the app already uses (ThemeManager, LocalizationManager,
/// NotificationCenter), so a change made here and a change made via the
/// command palette are the same change, never two sources of truth.
class SettingsWorkspace final : public QWidget {
    Q_OBJECT

public:
    SettingsWorkspace(std::shared_ptr<core::theme::ThemeManager> theme,
                     std::shared_ptr<core::i18n::LocalizationManager> localization,
                     std::shared_ptr<core::notifications::NotificationCenter> notifications,
                     std::shared_ptr<core::ai::AIEngine> aiEngine = nullptr,
                     std::shared_ptr<core::config::ConfigurationManager> config = nullptr,
                     std::shared_ptr<core::database::BackupManager> backupManager = nullptr,
                     QWidget* parent = nullptr);

signals:
    /// "Profile" settings are a whole panel elsewhere (ui::profile::ProfilePanel,
    /// opened from the header) rather than duplicated here — this just
    /// asks whoever owns the panel manager to open it.
    void openProfilePanelRequested();

private slots:
    void onSearchChanged(const QString& text);
    void onThemeComboChanged(int index);
    void onFontScaleSliderChanged(int value);
    void onLanguageComboChanged(int index);
    void onSilentModeToggled(bool checked);
    void syncFromTheme(nexus::core::theme::ThemeMode resolvedMode);
    void syncFontScale(double scale);
    void syncFromLocale(const QString& code);

private:
    QGroupBox* buildAppearanceSection();
    QGroupBox* buildAiProvidersSection();
    QGroupBox* buildLanguageSection();
    QGroupBox* buildNotificationsSection();
    QGroupBox* buildSystemSection();
    QGroupBox* buildProfileSection();
    QGroupBox* buildDiagnosticsSection();
    QGroupBox* buildBackupSection();
    void refreshBackupTable();
    void applyFilter(const QString& query);

    std::shared_ptr<core::theme::ThemeManager> theme_;
    std::shared_ptr<core::i18n::LocalizationManager> localization_;
    std::shared_ptr<core::notifications::NotificationCenter> notifications_;
    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::database::BackupManager> backupManager_;

    bool syncingFromExternalChange_ = false;

    QLineEdit* searchBox_ = nullptr;
    QGroupBox* appearanceGroup_ = nullptr;
    QGroupBox* aiProvidersGroup_ = nullptr;
    QGroupBox* languageGroup_ = nullptr;
    QGroupBox* notificationsGroup_ = nullptr;
    QGroupBox* systemGroup_ = nullptr;
    QGroupBox* profileGroup_ = nullptr;
    QGroupBox* diagnosticsGroup_ = nullptr;
    QGroupBox* backupGroup_ = nullptr;
    QTableWidget* backupTable_ = nullptr;

    QComboBox* themeCombo_ = nullptr;
    QSlider* fontScaleSlider_ = nullptr;
    QLabel* fontScaleValueLabel_ = nullptr;
    QComboBox* languageCombo_ = nullptr;
    QCheckBox* silentModeCheckbox_ = nullptr;
};

} // namespace nexus::ui::settings
