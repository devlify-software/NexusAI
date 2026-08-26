#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include <string>
#include <vector>

namespace nexus::core::ai {

class OllamaProvider final : public IAIProvider {
public:
    explicit OllamaProvider(std::string host = "http://localhost:11434");
    ~OllamaProvider() override = default;

    [[nodiscard]] std::string providerName() const override { return "Ollama"; }
    [[nodiscard]] std::vector<std::string> availableModels() const override;

    CompletionResponse generate(const CompletionRequest& request) override;
    void generateAsync(const CompletionRequest& request, StreamCallback callback) override;

    void setHost(const std::string& host) { host_ = host; }
    [[nodiscard]] std::string host() const { return host_; }

private:
    std::string host_;
    std::string defaultModel_ = "llama3";
};

} // namespace nexus::core::ai
