set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_profile STATIC
    src/AvatarWidget.cpp
    src/ProfilePanel.cpp
    include/nexus/ui/profile/AvatarWidget.hpp
    include/nexus/ui/profile/ProfilePanel.hpp
)

add_library(NexusAI::UiProfile ALIAS nexus_ui_profile)

target_include_directories(nexus_ui_profile
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_profile
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Profile
        NexusAI::Commands
        NexusAI::UiShell
    PRIVATE
        nexus_compiler_options
)
