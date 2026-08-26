set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_terminal STATIC
    src/TerminalWorkspace.cpp
    src/TerminalTabWidget.cpp
    include/nexus/ui/terminal/TerminalWorkspace.hpp
    include/nexus/ui/terminal/TerminalTabWidget.hpp
)

add_library(NexusAI::UiTerminal ALIAS nexus_ui_terminal)

target_include_directories(nexus_ui_terminal
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_terminal
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Terminal
        NexusAI::Config
        NexusAI::UiWidgets
    PRIVATE
        nlohmann_json::nlohmann_json
        nexus_compiler_options
)
