#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexus::core::ai {

struct ToolParameter {
    std::string name;
    std::string type;
    std::string description;
    bool required = true;
};

struct ToolDefinition {
    std::string name;
    std::string description;
    std::vector<ToolParameter> parameters;
    std::function<std::string(const std::unordered_map<std::string, std::string>& args)> handler;
};

class AgentToolEngine final {
public:
    AgentToolEngine();
    ~AgentToolEngine() = default;

    void registerTool(const ToolDefinition& tool);
    [[nodiscard]] std::vector<ToolDefinition> listTools() const;
    [[nodiscard]] bool hasTool(const std::string& name) const;

    std::string executeTool(const std::string& name,
                            const std::unordered_map<std::string, std::string>& args);

    [[nodiscard]] std::string formatToolsForSystemPrompt() const;

private:
    void registerDefaultTools();

    std::unordered_map<std::string, ToolDefinition> tools_;
};

} // namespace nexus::core::ai
