add_library(nexus_ui_explorer STATIC
    include/nexus/ui/explorer/WorkspaceExplorer.hpp
    src/WorkspaceExplorer.cpp
)

target_include_directories(nexus_ui_explorer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_explorer PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    nexus_compiler_options
)

set_target_properties(nexus_ui_explorer PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
