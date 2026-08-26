#include "Application.hpp"

#include "MainWindow.hpp"

#include "nexus/ui/widgets/ErrorDialog.hpp"
#include "nexus/ui/widgets/PermissionConfirmationDialog.hpp"
#include "nexus/core/ai/AgentMemoryStore.hpp"
#include "nexus/core/voice/VoiceEngine.hpp"
#include "nexus/core/security/PermissionManager.hpp"
#include "nexus/core/config/RenderingOptimizer.hpp"

#include <iostream>

#include "nexus/core/diagnostics/CrashHandler.hpp"
#include "nexus/ui/widgets/OnboardingWizard.hpp"

namespace nexus::app {

namespace {

core::logging::LogLevel parseLogLevel(const std::string& value) {
    if (value == "trace") return core::logging::LogLevel::Trace;
    if (value == "debug") return core::logging::LogLevel::Debug;
    if (value == "warn") return core::logging::LogLevel::Warn;
    if (value == "error") return core::logging::LogLevel::Error;
    if (value == "critical") return core::logging::LogLevel::Critical;
    return core::logging::LogLevel::Info;
}

} // namespace

Application::Application(int& argc, char** argv) : qtApp_(argc, argv) {
    core::diagnostics::CrashHandler::install();
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication::setApplicationName("NexusAI");
    QApplication::setApplicationVersion("0.1.0");
    QApplication::setOrganizationName("NexusAI");

    try {
        bootstrap();
    } catch (const std::exception& ex) {
        // Logger may not exist yet if bootstrap failed early, so this must
        // not depend on it.
        std::cerr << "Fatal error during application bootstrap: " << ex.what() << std::endl;
        ui::widgets::ErrorDialog::showError(
            nullptr, "NexusAI — Startup Failed",
            "NexusAI couldn't start up correctly and needs to close.", ex.what(),
            "Check the log file (if one was created) and the details above for what went "
            "wrong. If this keeps happening, the configuration file may be corrupted — try "
            "removing config/config.json to reset to defaults.");
        throw;
    }
}

Application::~Application() {
    if (logger_) {
        logger_->info("Application shutting down");
    }
}

void Application::bootstrap() {
    // 1. Logging — must come first so every later failure can be recorded.
    core::logging::LoggerConfig logConfig;
    logConfig.appName = "NexusAI";
    logConfig.logDirectory = "logs";
    logger_ = std::make_shared<core::logging::Logger>(logConfig);
    logger_->info("Logger initialized");

    // 2. Configuration.
    config_ = std::make_shared<core::config::ConfigurationManager>(
        std::filesystem::path("config") / "config.json", logger_.get());
    config_->load();
    config_->save(); // persist defaults/migrations back to disk on first run
    logger_->setLevel(parseLogLevel(config_->get<std::string>("logging.level", "info")));
    logger_->info("Configuration loaded (schema v" +
                  std::to_string(config_->schemaVersion()) + ")");

    if (config_->contains("ai.gemini_key")) qputenv("GEMINI_API_KEY", config_->get<std::string>("ai.gemini_key", "").c_str());
    if (config_->contains("ai.deepseek_key")) qputenv("DEEPSEEK_API_KEY", config_->get<std::string>("ai.deepseek_key", "").c_str());
    if (config_->contains("ai.groq_key")) qputenv("GROQ_API_KEY", config_->get<std::string>("ai.groq_key", "").c_str());
    if (config_->contains("ai.openai_key")) qputenv("OPENAI_API_KEY", config_->get<std::string>("ai.openai_key", "").c_str());
    if (config_->contains("ai.ollama_host")) qputenv("OLLAMA_HOST", config_->get<std::string>("ai.ollama_host", "").c_str());

    // 3. Service container — register the services other subsystems will
    //    depend on going forward (event bus, scheduler, database, etc. are
    //    added here in later phases).
    container_ = std::make_unique<core::di::ServiceContainer>();
    container_->registerSingleton<core::logging::Logger>(logger_);
    container_->registerSingleton<core::config::ConfigurationManager>(config_);

    theme_ = std::make_shared<core::theme::ThemeManager>(config_);
    container_->registerSingleton<core::theme::ThemeManager>(theme_);

    renderingOptimizer_ = std::make_shared<core::config::RenderingOptimizer>(config_);
    container_->registerSingleton<core::config::RenderingOptimizer>(renderingOptimizer_);

    localization_ = std::make_shared<core::i18n::LocalizationManager>(config_);
    container_->registerSingleton<core::i18n::LocalizationManager>(localization_);

    commands_ = std::make_shared<core::commands::CommandRegistry>();
    container_->registerSingleton<core::commands::CommandRegistry>(commands_);

    notifications_ = std::make_shared<core::notifications::NotificationCenter>();
    container_->registerSingleton<core::notifications::NotificationCenter>(notifications_);

    profile_ = std::make_shared<core::profile::ProfileManager>(config_);
    container_->registerSingleton<core::profile::ProfileManager>(profile_);

    db_ = std::make_shared<core::database::DatabaseManager>(std::filesystem::path("data") / "nexus.db");
    db_->migrate(1);
    container_->registerSingleton<core::database::DatabaseManager>(db_);

    eventBus_ = std::make_shared<core::events::EventBus>();
    container_->registerSingleton<core::events::EventBus>(eventBus_);

    aiEngine_ = std::make_shared<core::ai::AIEngine>();
    container_->registerSingleton<core::ai::AIEngine>(aiEngine_);

    chatStore_ = std::make_shared<core::chat::ConversationStore>(db_);
    container_->registerSingleton<core::chat::ConversationStore>(chatStore_);

    scheduler_ = std::make_shared<core::scheduler::TaskScheduler>();
    container_->registerSingleton<core::scheduler::TaskScheduler>(scheduler_);

    pluginManager_ = std::make_shared<core::plugins::PluginManager>();
    
    class BuiltinCorePlugin : public core::plugins::IPlugin {
    public:
        BuiltinCorePlugin(std::string name, std::string ver) : name_(std::move(name)), ver_(std::move(ver)) {}
        std::string name() const override { return name_; }
        std::string version() const override { return ver_; }
        bool initialize() override { return true; }
        void shutdown() override {}
    private:
        std::string name_;
        std::string ver_;
    };

    pluginManager_->registerPlugin(std::make_shared<BuiltinCorePlugin>("Git Integration Engine", "1.2.0"));
    pluginManager_->registerPlugin(std::make_shared<BuiltinCorePlugin>("Terminal Command Sandbox", "1.0.0"));
    pluginManager_->registerPlugin(std::make_shared<BuiltinCorePlugin>("Code Formatter & Linter", "2.1.0"));
    pluginManager_->registerPlugin(std::make_shared<BuiltinCorePlugin>("System Hardware Diagnostics", "1.4.2"));

    container_->registerSingleton<core::plugins::PluginManager>(pluginManager_);

    security_ = std::make_shared<core::security::SecurityPolicyManager>();
    container_->registerSingleton<core::security::SecurityPolicyManager>(security_);

    permissionManager_ = std::make_shared<core::security::PermissionManager>(config_);
    container_->registerSingleton<core::security::PermissionManager>(permissionManager_);

    permissionManager_->setPromptCallback([](
        const QString& agentId,
        core::security::PermissionScope scope,
        const QString& targetDetails,
        std::function<void(core::security::PermissionMode selectedMode)> responseHandler
    ) {
        ui::widgets::PermissionConfirmationDialog dialog(agentId, scope, targetDetails, false, nullptr);
        if (dialog.exec() == QDialog::Accepted || dialog.result() == QDialog::Accepted) {
            responseHandler(dialog.selectedMode());
        } else {
            responseHandler(core::security::PermissionMode::Deny);
        }
    });

    workflowEngine_ = std::make_shared<core::automation::WorkflowEngine>(eventBus_);
    container_->registerSingleton<core::automation::WorkflowEngine>(workflowEngine_);

    scanner_ = std::make_shared<core::filesystem::WorkspaceScanner>();
    container_->registerSingleton<core::filesystem::WorkspaceScanner>(scanner_);

    httpClient_ = std::make_shared<core::network::HttpClientManager>();
    container_->registerSingleton<core::network::HttpClientManager>(httpClient_);

    auto memoryStore = std::make_shared<core::ai::AgentMemoryStore>(db_);
    auto voiceEngine = std::make_shared<core::voice::VoiceEngine>(aiEngine_, nullptr, commands_, config_);

    logger_->info("Full Core Infrastructure: Database, EventBus, AIEngine, VoiceEngine, AgentMemoryStore, PermissionManager, RenderingOptimizer, Scheduler, PluginManager, Security, Automation, Filesystem & Network Services initialized");
    logger_->info("Service container initialized");
    logger_->info("Locale: " + localization_->currentLocale().toStdString());

    // 4. Main window.
    mainWindow_ = std::make_unique<MainWindow>(config_, theme_, commands_, notifications_,
                                              localization_, profile_, chatStore_, aiEngine_,
                                              pluginManager_, security_, workflowEngine_,
                                              voiceEngine, memoryStore, permissionManager_,
                                              renderingOptimizer_);
    logger_->info("Main window constructed");
}

int Application::run() {
    logger_->info("Entering Qt event loop");
    const QStringList args = QCoreApplication::arguments();
    const bool startMinimized = args.contains("--minimized") || args.contains("--background");
    if (!startMinimized) {
        mainWindow_->show();
        const bool firstRunDone = config_ ? config_->get<bool>("app.first_run_completed", false) : false;
        if (!firstRunDone) {
            ui::widgets::OnboardingWizard wizard(theme_, config_, mainWindow_.get());
            wizard.exec();
        }
    } else {
        logger_->info("Started in background mode (minimized to system tray)");
    }
    return QApplication::exec();
}

} // namespace nexus::app
