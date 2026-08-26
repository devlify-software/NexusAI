add_library(nexus_scheduler STATIC
    src/TaskScheduler.cpp
)

add_library(NexusAI::Scheduler ALIAS nexus_scheduler)

target_include_directories(nexus_scheduler
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_scheduler
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
