add_library(nexus_ai STATIC
    src/AIEngine.cpp
    src/MockAIProvider.cpp
    src/OllamaProvider.cpp
    src/OpenAIProvider.cpp
    src/GeminiProvider.cpp
    src/DeepSeekProvider.cpp
    src/GroqProvider.cpp
    src/AgentToolEngine.cpp
    src/AgentMemoryStore.cpp
    src/AgentExecutor.cpp
    include/nexus/core/ai/AgentMemoryStore.hpp
    include/nexus/core/ai/AgentExecutor.hpp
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
        NexusAI::Database
        NexusAI::Security
        nlohmann_json::nlohmann_json
    PRIVATE
        nexus_compiler_options
)
