add_library(nexus_di STATIC
    src/ServiceContainer.cpp
)

add_library(NexusAI::DI ALIAS nexus_di)

target_include_directories(nexus_di
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_di
    PRIVATE
        nexus_compiler_options
)
