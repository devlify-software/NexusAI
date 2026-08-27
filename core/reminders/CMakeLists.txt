add_library(nexus_reminders STATIC
    src/Reminder.cpp
    src/ReminderStore.cpp
    src/MemoryFactStore.cpp
    src/ReminderService.cpp
)

add_library(NexusAI::Reminders ALIAS nexus_reminders)

target_include_directories(nexus_reminders
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_reminders
    PUBLIC
        NexusAI::Database
        NexusAI::Scheduler
        NexusAI::Notifications
    PRIVATE
        nexus_compiler_options
)
