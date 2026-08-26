add_library(nexus_events STATIC
    src/EventBus.cpp
)

add_library(NexusAI::Events ALIAS nexus_events)

target_include_directories(nexus_events
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_events
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
