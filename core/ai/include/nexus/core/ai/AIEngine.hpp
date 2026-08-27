#pragma once

#include <functional>
#include <future>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nexus::core::ai {

struct CompletionRequest {
    std::string prompt;
    std::string model;
    double temperature = 0.7;
    int maxTokens = 1000;
    std::vector<std::pair<std::string, std::string>> conversationHistory; // role, content
};

struct CompletionResponse {
    std::string content;
    std::string modelUsed;
    int promptTokens = 0;
    int completionTokens = 0;
    bool success = true;
    std::string errorMessage;
};

using StreamCallback = std::function<void(const std::string& tokenChunk, bool isFinished)>;

class IAIProvider {
public:
    virtual ~IAIProvider() = default;

    [[nodiscard]] virtual std::string providerName() const = 0;
    [[nodiscard]] virtual std::vector<std::string> availableModels() const = 0;
    [[nodiscard]] virtual CompletionResponse generate(const CompletionRequest& request) = 0;
    virtual void generateAsync(const CompletionRequest& request,
                               StreamCallback callback) = 0;
};

class AgentToolEngine;

class AIEngine final {
public:
    AIEngine();
    ~AIEngine() = default;

    AIEngine(const AIEngine&) = delete;
    AIEngine& operator=(const AIEngine&) = delete;

    void registerProvider(std::shared_ptr<IAIProvider> provider);
    [[nodiscard]] std::vector<std::string> registeredProviders() const;

    void setActiveProvider(const std::string& name);
    [[nodiscard]] std::shared_ptr<IAIProvider> activeProvider() const;

    [[nodiscard]] std::shared_ptr<AgentToolEngine> toolEngine() const { return toolEngine_; }

    [[nodiscard]] CompletionResponse generate(const CompletionRequest& request);
    void generateAsync(const CompletionRequest& request, StreamCallback callback);

private:
    std::unordered_map<std::string, std::shared_ptr<IAIProvider>> providers_;
    std::string activeProviderName_;
    std::shared_ptr<AgentToolEngine> toolEngine_;
};

} // namespace nexus::core::ai
