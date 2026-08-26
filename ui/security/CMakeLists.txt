add_library(nexus_ui_security STATIC
    include/nexus/ui/security/SecurityWorkspace.hpp
    src/SecurityWorkspace.cpp
)

target_include_directories(nexus_ui_security PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_security PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    nexus_security
    nexus_compiler_options
)

set_target_properties(nexus_ui_security PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
