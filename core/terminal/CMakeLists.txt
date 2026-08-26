set(CMAKE_AUTOMOC ON)

add_library(nexus_terminal STATIC
    src/AnsiUtils.cpp
    src/TerminalSession.cpp
    include/nexus/core/terminal/TerminalSession.hpp
)

add_library(NexusAI::Terminal ALIAS nexus_terminal)

target_include_directories(nexus_terminal
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_terminal
    PUBLIC
        Qt6::Core
    PRIVATE
        nexus_compiler_options
)
