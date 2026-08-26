add_library(nexus_filesystem STATIC
    src/WorkspaceScanner.cpp
)

add_library(NexusAI::Filesystem ALIAS nexus_filesystem)

target_include_directories(nexus_filesystem
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_filesystem
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
