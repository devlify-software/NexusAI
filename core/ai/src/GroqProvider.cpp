#include "nexus/core/ai/GroqProvider.hpp"

#include <cstdlib>
#include <cstdio>
#include <memory>
#include <sstream>
#include <thread>
#include <array>

namespace nexus::core::ai {

GroqProvider::GroqProvider(std::string apiKey) : apiKey_(std::move(apiKey)) {
    if (apiKey_.empty()) {
        const char* envKey = std::getenv("GROQ_API_KEY");
        if (envKey) {
            apiKey_ = envKey;
        }
    }
}

std::vector<std::string> GroqProvider::availableModels() const {
    return {"llama-3.3-70b-versatile", "deepseek-r1-distill-llama-70b", "gemma2-9b-it", "mixtral-8x7b-32768"};
}

static std::string escapeJsonString(const std::string& input) {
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

CompletionResponse GroqProvider::generate(const CompletionRequest& request) {
    CompletionResponse resp;
    const std::string targetModel = request.model.empty() ? defaultModel_ : request.model;
    resp.modelUsed = targetModel;

    if (apiKey_.empty()) {
        resp.success = false;
        resp.errorMessage = "Groq API Key is missing. Set GROQ_API_KEY environment variable.";
        return resp;
    }

    std::ostringstream jsonPayload;
    jsonPayload << "{\"model\":\"" << escapeJsonString(targetModel) << "\","
                << "\"messages\":[{\"role\":\"user\",\"content\":\"" << escapeJsonString(request.prompt) << "\"}]}";

    std::ostringstream curlCmd;
    curlCmd << "curl -s -X POST \"https://api.groq.com/openai/v1/chat/completions\" "
            << "-H \"Content-Type: application/json\" "
            << "-H \"Authorization: Bearer " << apiKey_ << "\" "
            << "-d \"" << escapeJsonString(jsonPayload.str()) << "\" "
            << "--connect-timeout 5 --max-time 60";

    FILE* pipe = ::popen(curlCmd.str().c_str(), "r");
    if (!pipe) {
        resp.success = false;
        resp.errorMessage = "Failed to execute HTTP request to Groq API";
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
        resp.errorMessage = "Empty response received from Groq API";
        return resp;
    }

    auto pos = responseString.find("\"content\":\"");
    if (pos != std::string::npos) {
        pos += 11;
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

void GroqProvider::generateAsync(const CompletionRequest& request, StreamCallback callback) {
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
