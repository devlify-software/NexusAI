add_library(nexus_ai STATIC
    src/AIEngine.cpp
    src/MockAIProvider.cpp
    src/OllamaProvider.cpp
    src/OpenAIProvider.cpp
    src/GeminiProvider.cpp
    src/DeepSeekProvider.cpp
    src/GroqProvider.cpp
    src/AgentToolEngine.cpp
)

add_library(NexusAI::AI ALIAS nexus_ai)

target_include_directories(nexus_ai
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ai
    PUBLIC
        NexusAI::Logging
    PRIVATE
        nexus_compiler_options
)
