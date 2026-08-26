add_library(nexus_logging STATIC
    src/Logger.cpp
)

add_library(NexusAI::Logging ALIAS nexus_logging)

target_include_directories(nexus_logging
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_logging
    PUBLIC
        spdlog::spdlog
    PRIVATE
        nexus_compiler_options
)
