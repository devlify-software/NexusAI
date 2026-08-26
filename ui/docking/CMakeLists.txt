set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_docking STATIC
    src/PanelManager.cpp
    include/nexus/ui/docking/PanelManager.hpp
)

add_library(NexusAI::UiDocking ALIAS nexus_ui_docking)

target_include_directories(nexus_ui_docking
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_docking
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Config
    PRIVATE
        nlohmann_json::nlohmann_json
        nexus_compiler_options
)
