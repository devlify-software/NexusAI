set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_shell STATIC
    src/HeaderBar.cpp
    src/Sidebar.cpp
    src/AppStatusBar.cpp
    src/CommandPalette.cpp
    src/WindowStateStore.cpp
    src/LogsPanel.cpp
    src/RecentCommandsPanel.cpp
    src/InfoCard.cpp
    src/DashboardPage.cpp
    src/TrayManager.cpp
    include/nexus/ui/shell/HeaderBar.hpp
    include/nexus/ui/shell/Sidebar.hpp
    include/nexus/ui/shell/AppStatusBar.hpp
    include/nexus/ui/shell/CommandPalette.hpp
    include/nexus/ui/shell/LogsPanel.hpp
    include/nexus/ui/shell/RecentCommandsPanel.hpp
    include/nexus/ui/shell/InfoCard.hpp
    include/nexus/ui/shell/DashboardPage.hpp
    include/nexus/ui/shell/TrayManager.hpp
)

add_library(NexusAI::UiShell ALIAS nexus_ui_shell)

target_include_directories(nexus_ui_shell
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_shell
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Commands
        NexusAI::Config
        NexusAI::Theme
        NexusAI::Notifications
        NexusAI::Diagnostics
        NexusAI::UiWidgets
    PRIVATE
        nexus_compiler_options
)
