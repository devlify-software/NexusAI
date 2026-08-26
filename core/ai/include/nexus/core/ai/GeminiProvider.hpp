#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include <string>
#include <vector>

namespace nexus::core::ai {

class GeminiProvider final : public IAIProvider {
public:
    explicit GeminiProvider(std::string apiKey = "");
    ~GeminiProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "GoogleGemini"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override;

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;

    void setApiKey(const std::string& key) { apiKey_ = key; }
    [[nodiscard]] std::string apiKey() const { return apiKey_; }

private:
    std::string apiKey_;
    std::string defaultModel_ = "gemini-1.5-flash";
};

} // namespace nexus::core::ai
