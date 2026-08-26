#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include <string>
#include <vector>

namespace nexus::core::ai {

class DeepSeekProvider final : public IAIProvider {
public:
    explicit DeepSeekProvider(std::string apiKey = "");
    ~DeepSeekProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "DeepSeek"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override;

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;

    void setApiKey(const std::string& key) { apiKey_ = key; }
    [[nodiscard]] std::string apiKey() const { return apiKey_; }

private:
    std::string apiKey_;
    std::string defaultModel_ = "deepseek-chat";
};

} // namespace nexus::core::ai
