set(CMAKE_AUTOMOC ON)

add_library(nexus_diagnostics STATIC
    src/AutoStartManager.cpp
    src/CrashHandler.cpp
    src/ProcessMetrics.cpp
    src/SystemInfo.cpp
    src/UpdateManager.cpp
    include/nexus/core/diagnostics/AutoStartManager.hpp
    include/nexus/core/diagnostics/CrashHandler.hpp
    include/nexus/core/diagnostics/UpdateManager.hpp
)

add_library(NexusAI::Diagnostics ALIAS nexus_diagnostics)

set_target_properties(nexus_diagnostics PROPERTIES
    AUTOMOC ON
)

target_include_directories(nexus_diagnostics
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_diagnostics
    PUBLIC
        Qt6::Core
        Qt6::Network
    PRIVATE
        nexus_compiler_options
)
