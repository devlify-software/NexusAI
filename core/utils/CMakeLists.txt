add_library(nexus_utils STATIC
    src/StringUtils.cpp
)

add_library(NexusAI::Utils ALIAS nexus_utils)

target_include_directories(nexus_utils
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_utils
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
