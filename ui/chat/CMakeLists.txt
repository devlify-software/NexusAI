set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_chat STATIC
    src/ChatWorkspace.cpp
    include/nexus/ui/chat/ChatWorkspace.hpp
)

add_library(NexusAI::UiChat ALIAS nexus_ui_chat)

target_include_directories(nexus_ui_chat
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_chat
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        NexusAI::AI
        NexusAI::Chat
        NexusAI::UiWidgets
    PRIVATE
        nexus_compiler_options
)
