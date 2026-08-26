#include "nexus/core/network/HttpClientManager.hpp"

#include <array>
#include <cstdio>
#include <sstream>

namespace nexus::core::network {

HttpResponse HttpClientManager::get(const std::string& url,
                                   const std::unordered_map<std::string, std::string>& headers) const {
    HttpResponse response;
    std::ostringstream cmd;
    cmd << "curl -s -S -w \"\\n%{http_code}\"";
    for (const auto& [key, val] : headers) {
        cmd << " -H \"" << key << ": " << val << "\"";
    }
    cmd << " \"" << url << "\"";

    FILE* pipe = ::popen(cmd.str().c_str(), "r");
    if (!pipe) {
        response.success = false;
        response.errorMessage = "Failed to spawn curl command";
        return response;
    }

    std::array<char, 256> buffer;
    std::string output;
    while (::fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        output += buffer.data();
    }
    ::pclose(pipe);

    auto lastPos = output.find_last_of('\n');
    if (lastPos != std::string::npos && lastPos + 1 < output.size()) {
        try {
            response.statusCode = std::stoi(output.substr(lastPos + 1));
            response.body = output.substr(0, lastPos);
            response.success = (response.statusCode >= 200 && response.statusCode < 300);
        } catch (...) {
            response.body = output;
            response.statusCode = 200;
            response.success = true;
        }
    } else {
        response.body = output;
        response.statusCode = 200;
        response.success = true;
    }
    return response;
}

HttpResponse HttpClientManager::post(const std::string& url,
                                    const std::string& body,
                                    const std::unordered_map<std::string, std::string>& headers) const {
    HttpResponse response;
    std::ostringstream cmd;
    cmd << "curl -s -S -w \"\\n%{http_code}\" -X POST";
    for (const auto& [key, val] : headers) {
        cmd << " -H \"" << key << ": " << val << "\"";
    }
    cmd << " -d " << '\'' << body << '\'' << " \"" << url << "\"";

    FILE* pipe = ::popen(cmd.str().c_str(), "r");
    if (!pipe) {
        response.success = false;
        response.errorMessage = "Failed to spawn curl command";
        return response;
    }

    std::array<char, 256> buffer;
    std::string output;
    while (::fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        output += buffer.data();
    }
    ::pclose(pipe);

    auto lastPos = output.find_last_of('\n');
    if (lastPos != std::string::npos && lastPos + 1 < output.size()) {
        try {
            response.statusCode = std::stoi(output.substr(lastPos + 1));
            response.body = output.substr(0, lastPos);
            response.success = (response.statusCode >= 200 && response.statusCode < 300);
        } catch (...) {
            response.body = output;
            response.statusCode = 200;
            response.success = true;
        }
    } else {
        response.body = output;
        response.statusCode = 200;
        response.success = true;
    }
    return response;
}

} // namespace nexus::core::network
