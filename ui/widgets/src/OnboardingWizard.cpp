#include "nexus/ui/widgets/OnboardingWizard.hpp"
#include "nexus/core/theme/ThemeManager.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QGroupBox>

namespace nexus::ui::widgets {

OnboardingWizard::OnboardingWizard(
    std::shared_ptr<core::theme::ThemeManager> themeManager,
    std::shared_ptr<core::config::ConfigurationManager> configManager,
    QWidget* parent
) : QDialog(parent), themeManager_(std::move(themeManager)), configManager_(std::move(configManager)) {
    setWindowTitle(tr("Welcome to NexusAI — Setup Wizard"));
    resize(640, 480);
    setModal(true);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setupUi();
}

void OnboardingWizard::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);

    auto* stackedWidget = new QStackedWidget(this);
    stackedWidget->addWidget(createWelcomePage());
    stackedWidget->addWidget(createPermissionsPage());
    stackedWidget->addWidget(createAiModelsPage());
    stackedWidget->addWidget(createTourPage());

    mainLayout->addWidget(stackedWidget, 1);

    auto* navLayout = new QHBoxLayout();
    auto* backBtn = new QPushButton(tr("Back"), this);
    auto* nextBtn = new QPushButton(tr("Next"), this);
    nextBtn->setCursor(Qt::PointingHandCursor);
    nextBtn->setStyleSheet("background-color: #00bcd4; color: #000; font-weight: bold; padding: 8px 16px; border-radius: 4px;");

    backBtn->setEnabled(false);
    navLayout->addWidget(backBtn);
    navLayout->addStretch();
    navLayout->addWidget(nextBtn);

    mainLayout->addLayout(navLayout);

    connect(stackedWidget, &QStackedWidget::currentChanged, this, [stackedWidget, backBtn, nextBtn](int index) {
        backBtn->setEnabled(index > 0);
        if (index == stackedWidget->count() - 1) {
            nextBtn->setText(tr("Get Started"));
        } else {
            nextBtn->setText(tr("Next"));
        }
    });

    connect(backBtn, &QPushButton::clicked, this, [stackedWidget]() {
        if (stackedWidget->currentIndex() > 0) {
            stackedWidget->setCurrentIndex(stackedWidget->currentIndex() - 1);
        }
    });

    connect(nextBtn, &QPushButton::clicked, this, [this, stackedWidget]() {
        if (stackedWidget->currentIndex() < stackedWidget->count() - 1) {
            stackedWidget->setCurrentIndex(stackedWidget->currentIndex() + 1);
        } else {
            if (configManager_) {
                configManager_->set("app.first_run_completed", true);
                configManager_->save();
            }
            accept();
        }
    });
}

QWidget* OnboardingWizard::createWelcomePage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel(tr("Welcome to NexusAI"), page);
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #00bcd4;");
    layout->addWidget(title);

    auto* desc = new QLabel(tr("NexusAI is your high-performance, native offline-first desktop AI assistant & autonomous agent workspace."), page);
    desc->setWordWrap(true);
    layout->addWidget(desc);

    auto* themeGroup = new QGroupBox(tr("Select Interface Theme"), page);
    auto* groupLayout = new QVBoxLayout(themeGroup);

    auto* themeCombo = new QComboBox(themeGroup);
    themeCombo->addItems({tr("Dark Theme (Recommended)"), tr("Light Theme"), tr("Auto (System Default)"), tr("High Contrast")});
    connect(themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (!themeManager_) return;
        if (idx == 0) themeManager_->applyTheme(core::theme::ThemeMode::Dark);
        else if (idx == 1) themeManager_->applyTheme(core::theme::ThemeMode::Light);
        else if (idx == 2) themeManager_->applyTheme(core::theme::ThemeMode::Auto);
        else if (idx == 3) themeManager_->applyTheme(core::theme::ThemeMode::HighContrast);
    });
    groupLayout->addWidget(themeCombo);
    layout->addWidget(themeGroup);
    layout->addStretch();
    return page;
}

QWidget* OnboardingWizard::createPermissionsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel(tr("Privacy & System Permissions"), page);
    title->setStyleSheet("font-size: 20px; font-weight: bold;");
    layout->addWidget(title);

    auto* micCb = new QCheckBox(tr("Enable Local Microphone Capture (hands-free Jarvis voice assistant)"), page);
    micCb->setChecked(true);
    layout->addWidget(micCb);

    auto* trayCb = new QCheckBox(tr("Run in System Tray on Close (fast background wake)"), page);
    trayCb->setChecked(true);
    layout->addWidget(trayCb);

    auto* notifyCb = new QCheckBox(tr("Enable OS Desktop Notifications"), page);
    notifyCb->setChecked(true);
    layout->addWidget(notifyCb);

    auto* offlineCb = new QCheckBox(tr("Enforce Strict Offline Mode (block all remote connections)"), page);
    layout->addWidget(offlineCb);

    connect(offlineCb, &QCheckBox::toggled, this, [this](bool checked) {
        if (configManager_) {
            configManager_->set("network.work_offline", checked);
        }
    });

    layout->addStretch();
    return page;
}

QWidget* OnboardingWizard::createAiModelsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel(tr("Configure AI Providers"), page);
    title->setStyleSheet("font-size: 20px; font-weight: bold;");
    layout->addWidget(title);

    auto* note = new QLabel(tr("Enter your API keys now, or use local Ollama inference with zero setup. Credentials are stored securely."), page);
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* geminiKey = new QLineEdit(page);
    geminiKey->setPlaceholderText(tr("Google Gemini API Key (optional)"));
    geminiKey->setEchoMode(QLineEdit::Password);
    layout->addWidget(geminiKey);

    auto* ollamaHost = new QLineEdit(page);
    ollamaHost->setPlaceholderText(tr("Ollama Host URL (default: http://localhost:11434)"));
    layout->addWidget(ollamaHost);

    connect(geminiKey, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (configManager_ && !text.isEmpty()) {
            configManager_->set("ai.gemini_key", text.toStdString());
        }
    });

    layout->addStretch();
    return page;
}

QWidget* OnboardingWizard::createTourPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel(tr("You're Ready to Go!"), page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #00bcd4;");
    layout->addWidget(title);

    auto* info = new QLabel(tr("• Use Ctrl+K to open the Command Palette at any time.\n"
                               "• Use Ctrl+B to toggle the Navigation Sidebar.\n"
                               "• Voice Assistant shortcut: Click the microphone in the status bar or floating widget.\n"
                               "• All data remains local, private, and under your control."), page);
    info->setWordWrap(true);
    layout->addWidget(info);

    layout->addStretch();
    return page;
}

} // namespace nexus::ui::widgets
