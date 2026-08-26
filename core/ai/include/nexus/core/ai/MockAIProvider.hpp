#pragma once

#include "nexus/core/ai/AIEngine.hpp"

namespace nexus::core::ai {

class MockAIProvider final : public IAIProvider {
public:
    MockAIProvider() = default;
    ~MockAIProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "MockAI"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override {
        return {"nexus-mock-v1", "nexus-fast-v1"};
    }

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;
};

} // namespace nexus::core::ai
