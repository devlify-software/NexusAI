set(CMAKE_AUTOMOC ON)

add_library(nexus_voice STATIC
    src/VoiceEngine.cpp
    include/nexus/core/voice/VoiceEngine.hpp
)

add_library(NexusAI::Voice ALIAS nexus_voice)

target_include_directories(nexus_voice
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_voice
    PUBLIC
        Qt6::Core
        Qt6::Concurrent
        NexusAI::AI
        NexusAI::Commands
        NexusAI::Config
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)

if(TARGET Qt6::Multimedia)
    target_link_libraries(nexus_voice PUBLIC Qt6::Multimedia)
endif()
