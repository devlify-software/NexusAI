add_library(nexus_network STATIC
    src/HttpClientManager.cpp
)

add_library(NexusAI::Network ALIAS nexus_network)

target_include_directories(nexus_network
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_network
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
