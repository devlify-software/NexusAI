set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_devtools STATIC
    src/ConfigViewerWidget.cpp
    src/DebugConsoleWidget.cpp
    src/PerformanceMonitorWidget.cpp
    src/DevToolsWorkspace.cpp
    include/nexus/ui/devtools/ConfigViewerWidget.hpp
    include/nexus/ui/devtools/DebugConsoleWidget.hpp
    include/nexus/ui/devtools/PerformanceMonitorWidget.hpp
    include/nexus/ui/devtools/DevToolsWorkspace.hpp
)

add_library(NexusAI::UiDevTools ALIAS nexus_ui_devtools)

target_include_directories(nexus_ui_devtools
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_devtools
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Commands
        NexusAI::Config
        NexusAI::Diagnostics
        NexusAI::Events
        NexusAI::Plugins
        NexusAI::UiShell
        NexusAI::UiWidgets
    PRIVATE
        nexus_compiler_options
)
