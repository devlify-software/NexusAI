add_library(nexus_plugins STATIC
    src/PluginManager.cpp
)

add_library(NexusAI::Plugins ALIAS nexus_plugins)

target_include_directories(nexus_plugins
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_plugins
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
