#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/ai/AgentToolEngine.hpp"
#include "nexus/core/ai/MockAIProvider.hpp"
#include "nexus/core/ai/OllamaProvider.hpp"
#include "nexus/core/ai/OpenAIProvider.hpp"
#include "nexus/core/ai/GeminiProvider.hpp"
#include "nexus/core/ai/DeepSeekProvider.hpp"
#include "nexus/core/ai/GroqProvider.hpp"

#include <stdexcept>

namespace nexus::core::ai {

AIEngine::AIEngine() {
    toolEngine_ = std::make_shared<AgentToolEngine>();
    registerProvider(std::make_shared<MockAIProvider>());
    registerProvider(std::make_shared<OllamaProvider>());
    registerProvider(std::make_shared<OpenAIProvider>());
    registerProvider(std::make_shared<GeminiProvider>());
    registerProvider(std::make_shared<DeepSeekProvider>());
    registerProvider(std::make_shared<GroqProvider>());
    // Ollama is local, offline, and set as the automatic default provider
    setActiveProvider("Ollama");
}

void AIEngine::registerProvider(std::shared_ptr<IAIProvider> provider) {
    if (!provider) return;
    providers_[provider->providerName()] = provider;
    if (activeProviderName_.empty()) {
        activeProviderName_ = provider->providerName();
    }
}

std::vector<std::string> AIEngine::registeredProviders() const {
    std::vector<std::string> names;
    names.reserve(providers_.size());
    for (const auto& [name, _] : providers_) {
        names.push_back(name);
    }
    return names;
}

void AIEngine::setActiveProvider(const std::string& name) {
    if (providers_.find(name) != providers_.end()) {
        activeProviderName_ = name;
    }
}

std::shared_ptr<IAIProvider> AIEngine::activeProvider() const {
    auto it = providers_.find(activeProviderName_);
    if (it != providers_.end()) {
        return it->second;
    }
    // Default offline fallback if active provider is missing
    auto ollamaIt = providers_.find("Ollama");
    if (ollamaIt != providers_.end()) {
        return ollamaIt->second;
    }
    return nullptr;
}

CompletionResponse AIEngine::generate(const CompletionRequest& request) {
    auto provider = activeProvider();
    if (!provider) {
        CompletionResponse err;
        err.success = false;
        err.errorMessage = "No active AI provider configured";
        return err;
    }
    auto resp = provider->generate(request);

    // Automatic local offline failover: if cloud provider fails, execute locally via Ollama
    if (!resp.success && activeProviderName_ != "Ollama") {
        auto ollamaIt = providers_.find("Ollama");
        if (ollamaIt != providers_.end()) {
            auto offlineResp = ollamaIt->second->generate(request);
            if (offlineResp.success) {
                return offlineResp;
            }
        }
    }
    return resp;
}

void AIEngine::generateAsync(const CompletionRequest& request, StreamCallback callback) {
    auto provider = activeProvider();
    if (!provider) {
        if (callback) {
            callback("Error: No active AI provider configured", true);
        }
        return;
    }
    provider->generateAsync(request, std::move(callback));
}

} // namespace nexus::core::ai
