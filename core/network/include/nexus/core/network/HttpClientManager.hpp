#pragma once

#include <string>
#include <unordered_map>

namespace nexus::core::network {

struct HttpResponse {
    int statusCode = 0;
    std::string body;
    std::string errorMessage;
    bool success = false;
};

class HttpClientManager final {
public:
    HttpClientManager() = default;
    ~HttpClientManager() = default;

    [[nodiscard]] HttpResponse get(const std::string& url,
                                   const std::unordered_map<std::string, std::string>& headers = {}) const;

    [[nodiscard]] HttpResponse post(const std::string& url,
                                    const std::string& body,
                                    const std::unordered_map<std::string, std::string>& headers = {}) const;
};

} // namespace nexus::core::network
