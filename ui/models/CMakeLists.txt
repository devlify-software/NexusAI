add_library(nexus_ui_models STATIC
    include/nexus/ui/models/ModelsWorkspace.hpp
    src/ModelsWorkspace.cpp
)

target_include_directories(nexus_ui_models PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_models PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    nexus_ai
    nexus_compiler_options
)

set_target_properties(nexus_ui_models PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
