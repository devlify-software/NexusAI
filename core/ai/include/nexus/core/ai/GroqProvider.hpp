#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include <string>
#include <vector>

namespace nexus::core::ai {

class GroqProvider final : public IAIProvider {
public:
    explicit GroqProvider(std::string apiKey = "");
    ~GroqProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "Groq"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override;

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;

    void setApiKey(const std::string& key) { apiKey_ = key; }
    [[nodiscard]] std::string apiKey() const { return apiKey_; }

private:
    std::string apiKey_;
    std::string defaultModel_ = "llama-3.3-70b-versatile";
};

} // namespace nexus::core::ai
