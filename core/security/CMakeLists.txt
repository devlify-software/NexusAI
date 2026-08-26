add_library(nexus_security STATIC
    src/SecurityPolicyManager.cpp
)

add_library(NexusAI::Security ALIAS nexus_security)

target_include_directories(nexus_security
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_security
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
