add_library(nexus_ui_plugins STATIC
    include/nexus/ui/plugins/PluginsWorkspace.hpp
    src/PluginsWorkspace.cpp
)

target_include_directories(nexus_ui_plugins PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_plugins PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    nexus_plugins
    nexus_compiler_options
)

set_target_properties(nexus_ui_plugins PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
