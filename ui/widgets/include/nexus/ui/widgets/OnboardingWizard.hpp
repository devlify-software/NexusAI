#pragma once

#include <QDialog>
#include <memory>

namespace nexus::core::config { class ConfigurationManager; }
namespace nexus::core::theme { class ThemeManager; }

namespace nexus::ui::widgets {

class OnboardingWizard : public QDialog {
    Q_OBJECT

public:
    explicit OnboardingWizard(
        std::shared_ptr<core::theme::ThemeManager> themeManager,
        std::shared_ptr<core::config::ConfigurationManager> configManager,
        QWidget* parent = nullptr
    );
    ~OnboardingWizard() override = default;

private:
    void setupUi();
    QWidget* createWelcomePage();
    QWidget* createPermissionsPage();
    QWidget* createAiModelsPage();
    QWidget* createTourPage();

    std::shared_ptr<core::theme::ThemeManager> themeManager_;
    std::shared_ptr<core::config::ConfigurationManager> configManager_;
};

} // namespace nexus::ui::widgets
