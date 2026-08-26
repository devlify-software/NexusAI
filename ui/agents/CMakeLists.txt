add_library(nexus_ui_agents STATIC
    include/nexus/ui/agents/AgentsWorkspace.hpp
    src/AgentsWorkspace.cpp
)

target_include_directories(nexus_ui_agents PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(nexus_ui_agents PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    NexusAI::UiWidgets
    NexusAI::AI
    NexusAI::Database
    NexusAI::Security
    nexus_compiler_options
)

set_target_properties(nexus_ui_agents PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)
