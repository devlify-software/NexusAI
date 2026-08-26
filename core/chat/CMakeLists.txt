add_library(nexus_chat STATIC
    src/ConversationStore.cpp
    src/MarkdownUtils.cpp
)

add_library(NexusAI::Chat ALIAS nexus_chat)

target_include_directories(nexus_chat
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_chat
    PUBLIC
        nlohmann_json::nlohmann_json
        NexusAI::Database
    PRIVATE
        nexus_compiler_options
)
