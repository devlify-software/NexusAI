add_library(nexus_automation STATIC
    src/WorkflowEngine.cpp
)

add_library(NexusAI::Automation ALIAS nexus_automation)

target_include_directories(nexus_automation
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_automation
    PUBLIC
        NexusAI::Events
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
