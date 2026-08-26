set(CMAKE_AUTOMOC ON)

add_library(nexus_notifications STATIC
    src/NotificationCenter.cpp
    include/nexus/core/notifications/NotificationCenter.hpp
)

add_library(NexusAI::Notifications ALIAS nexus_notifications)

target_include_directories(nexus_notifications
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_notifications
    PUBLIC
        Qt6::Core
    PRIVATE
        nexus_compiler_options
)
