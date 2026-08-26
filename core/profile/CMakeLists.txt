set(CMAKE_AUTOMOC ON)

add_library(nexus_profile STATIC
    src/Initials.cpp
    src/ProfileManager.cpp
    include/nexus/core/profile/ProfileManager.hpp
)

add_library(NexusAI::Profile ALIAS nexus_profile)

target_include_directories(nexus_profile
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_profile
    PUBLIC
        Qt6::Core
        NexusAI::Config
    PRIVATE
        nlohmann_json::nlohmann_json
        nexus_compiler_options
)
