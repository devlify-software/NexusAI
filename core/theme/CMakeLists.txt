set(CMAKE_AUTOMOC ON)

add_library(nexus_theme STATIC
    src/ThemeManager.cpp
    include/nexus/core/theme/ThemeManager.hpp
)

add_library(NexusAI::Theme ALIAS nexus_theme)

target_include_directories(nexus_theme
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_theme
    PUBLIC
        Qt6::Core
        Qt6::Gui
        NexusAI::Config
    PRIVATE
        nexus_compiler_options
)
