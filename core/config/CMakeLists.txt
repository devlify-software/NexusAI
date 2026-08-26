set(CMAKE_AUTOMOC ON)

add_library(nexus_config STATIC
    src/ConfigurationManager.cpp
    src/RenderingOptimizer.cpp
    include/nexus/core/config/RenderingOptimizer.hpp
    include/nexus/core/config/ConfigurationManager.hpp
)

add_library(NexusAI::Config ALIAS nexus_config)

target_include_directories(nexus_config
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_config
    PUBLIC
        Qt6::Core
        Qt6::Gui
        nlohmann_json::nlohmann_json
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
