add_library(nexus_diagnostics STATIC
    src/ProcessMetrics.cpp
    src/SystemInfo.cpp
)

add_library(NexusAI::Diagnostics ALIAS nexus_diagnostics)

target_include_directories(nexus_diagnostics
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_diagnostics
    PUBLIC
        Qt6::Core
    PRIVATE
        nexus_compiler_options
)
