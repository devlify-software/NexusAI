#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include <string>
#include <vector>

namespace nexus::core::ai {

class OpenAIProvider final : public IAIProvider {
public:
    explicit OpenAIProvider(std::string apiKey = "");
    ~OpenAIProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "OpenAI"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override;

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;

    void setApiKey(const std::string& key) { apiKey_ = key; }
    [[nodiscard]] std::string apiKey() const { return apiKey_; }

private:
    std::string apiKey_;
    std::string defaultModel_ = "gpt-4o-mini";
};

} // namespace nexus::core::ai
