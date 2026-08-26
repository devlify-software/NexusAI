set(CMAKE_AUTOMOC ON)

add_library(nexus_security STATIC
    src/SecurityPolicyManager.cpp
    src/PermissionManager.cpp
    src/SecureKeyringManager.cpp
    include/nexus/core/security/PermissionManager.hpp
    include/nexus/core/security/SecurityPolicyManager.hpp
    include/nexus/core/security/SecureKeyringManager.hpp
)

add_library(NexusAI::Security ALIAS nexus_security)

target_include_directories(nexus_security
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_security
    PUBLIC
        Qt6::Core
        NexusAI::Config
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
