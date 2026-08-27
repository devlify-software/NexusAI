add_library(nexus_database STATIC
    src/DatabaseManager.cpp
    src/BackupManager.cpp
)

add_library(NexusAI::Database ALIAS nexus_database)

target_include_directories(nexus_database
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_database
    PUBLIC
        SQLite::SQLite3
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
