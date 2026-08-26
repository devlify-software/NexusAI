add_library(nexus_commands STATIC
    src/CommandRegistry.cpp
)

add_library(NexusAI::Commands ALIAS nexus_commands)

target_include_directories(nexus_commands
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_commands
    PRIVATE
        nexus_compiler_options
)
