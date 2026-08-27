set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(NexusAI
    src/main.cpp
    src/Application.cpp
    src/MainWindow.cpp
    include/Application.hpp
    include/MainWindow.hpp
    ${CMAKE_SOURCE_DIR}/resources/translations/translations.qrc
)

target_include_directories(NexusAI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(NexusAI
    PRIVATE
        Qt6::Core
        Qt6::Widgets
        NexusAI::AI
        NexusAI::Voice
        NexusAI::Database
        NexusAI::Events
        NexusAI::Logging
        NexusAI::Config
        NexusAI::DI
        NexusAI::Theme
        NexusAI::Commands
        NexusAI::UiShell
        NexusAI::UiDocking
        NexusAI::UiChat
        NexusAI::UiTerminal
        NexusAI::UiDevTools
        NexusAI::Notifications
        NexusAI::UiNotifications
        NexusAI::UiWidgets
        NexusAI::I18n
        NexusAI::Profile
        NexusAI::UiProfile
        NexusAI::UiSettings
        nexus_ui_models
        nexus_ui_plugins
        nexus_ui_security
        nexus_ui_automation
        nexus_ui_agents
        nexus_ui_knowledge
        nexus_ui_media
        nexus_ui_explorer
        nexus_ui_help
        NexusAI::Scheduler
        NexusAI::Reminders
        NexusAI::Plugins
        NexusAI::Security
        NexusAI::Automation
        NexusAI::Filesystem
        NexusAI::Network
        NexusAI::Utils
        nexus_compiler_options
)
