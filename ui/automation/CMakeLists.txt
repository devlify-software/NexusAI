add_library(nexus_ui_automation STATIC
    include/nexus/ui/automation/AutomationWorkspace.hpp
    src/AutomationWorkspace.cpp
)

target_include_directories(nexus_ui_automation PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_automation PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    nexus_automation
    nexus_compiler_options
)

set_target_properties(nexus_ui_automation PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
