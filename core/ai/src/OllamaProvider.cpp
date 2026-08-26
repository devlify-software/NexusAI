#include "nexus/core/ai/OllamaProvider.hpp"

#include <chrono>
#include <cstdio>
#include <memory>
#include <sstream>
#include <thread>
#include <array>

namespace nexus::core::ai {

OllamaProvider::OllamaProvider(std::string host) : host_(std::move(host)) {}

std::vector<std::string> OllamaProvider::availableModels() const {
    return {"llama3", "mistral", "codellama", "qwen2", "gemma", "phi3"};
}

static std::string escapeJson(const std::string& input) {
    std::ostringstream ss;
    for (char c : input) {
        switch (c) {
            case '"':  ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b";  break;
            case '\f': ss << "\\f";  break;
            case '\n': ss << "\\n";  break;
            case '\r': ss << "\\r";  break;
            case '\t': ss << "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    ss << "\\u" << std::hex << (int)c;
                } else {
                    ss << c;
                }
                break;
        }
    }
    return ss.str();
}

CompletionResponse OllamaProvider::generate(const CompletionRequest& request) {
    CompletionResponse resp;
    const std::string targetModel = request.model.empty() ? defaultModel_ : request.model;
    resp.modelUsed = targetModel;

    std::ostringstream jsonPayload;
    jsonPayload << "{\"model\":\"" << escapeJson(targetModel) << "\","
                << "\"prompt\":\"" << escapeJson(request.prompt) << "\","
                << "\"stream\":false}";

    std::ostringstream curlCmd;
    curlCmd << "curl -s -X POST \"" << host_ << "/api/generate\" "
            << "-H \"Content-Type: application/json\" "
            << "-d \"" << escapeJson(jsonPayload.str()) << "\" "
            << "--connect-timeout 5 --max-time 60";

    FILE* pipe = ::popen(curlCmd.str().c_str(), "r");
    if (!pipe) {
        resp.success = false;
        resp.errorMessage = "Failed to execute HTTP request pipeline to Ollama host: " + host_;
        return resp;
    }

    std::array<char, 512> buffer;
    std::string responseString;
    while (::fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        responseString += buffer.data();
    }
    ::pclose(pipe);

    if (responseString.empty()) {
        resp.success = false;
        resp.errorMessage = "Could not connect to Ollama service at " + host_ + ". Make sure Ollama is running ('ollama serve').";
        return resp;
    }

    // Simple JSON response parsing for `"response":"..."`
    auto pos = responseString.find("\"response\":\"");
    if (pos != std::string::npos) {
        pos += 12;
        std::string content;
        bool escaped = false;
        for (size_t i = pos; i < responseString.size(); ++i) {
            char c = responseString[i];
            if (escaped) {
                if (c == 'n') content += '\n';
                else if (c == 't') content += '\t';
                else if (c == 'r') content += '\r';
                else content += c;
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                break;
            } else {
                content += c;
            }
        }
        resp.content = content;
        resp.success = true;
    } else {
        resp.content = responseString;
        resp.success = true;
    }

    return resp;
}

void OllamaProvider::generateAsync(const CompletionRequest& request, StreamCallback callback) {
    std::thread([this, request, callback = std::move(callback)]() {
        auto resp = generate(request);
        if (callback) {
            if (resp.success) {
                callback(resp.content, true);
            } else {
                callback("Error: " + resp.errorMessage, true);
            }
        }
    }).detach();
}

} // namespace nexus::core::ai
