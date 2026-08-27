set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_settings STATIC
    src/SettingsWorkspace.cpp
    include/nexus/ui/settings/SettingsWorkspace.hpp
)

add_library(NexusAI::UiSettings ALIAS nexus_ui_settings)

target_include_directories(nexus_ui_settings
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_settings
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Theme
        NexusAI::I18n
        NexusAI::Notifications
        NexusAI::Diagnostics
        NexusAI::UiWidgets
        NexusAI::Database
    PRIVATE
        nexus_compiler_options
)
