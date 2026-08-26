set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_notifications STATIC
    src/ToastOverlay.cpp
    src/NotificationHistoryPanel.cpp
    include/nexus/ui/notifications/ToastOverlay.hpp
    include/nexus/ui/notifications/NotificationHistoryPanel.hpp
)

add_library(NexusAI::UiNotifications ALIAS nexus_ui_notifications)

target_include_directories(nexus_ui_notifications
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_notifications
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::Notifications
        NexusAI::UiWidgets
        NexusAI::I18n
    PRIVATE
        nexus_compiler_options
)
