#include "nexus/core/ai/AgentToolEngine.hpp"

#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace nexus::core::ai {

AgentToolEngine::AgentToolEngine() {
    registerDefaultTools();
}

void AgentToolEngine::registerTool(const ToolDefinition& tool) {
    tools_[tool.name] = tool;
}

std::vector<ToolDefinition> AgentToolEngine::listTools() const {
    std::vector<ToolDefinition> list;
    list.reserve(tools_.size());
    for (const auto& [_, tool] : tools_) {
        list.push_back(tool);
    }
    return list;
}

bool AgentToolEngine::hasTool(const std::string& name) const {
    return tools_.find(name) != tools_.end();
}

std::string AgentToolEngine::executeTool(const std::string& name,
                                         const std::unordered_map<std::string, std::string>& args) {
    auto it = tools_.find(name);
    if (it == tools_.end()) {
        return "Error: Tool '" + name + "' not found.";
    }
    try {
        return it->second.handler(args);
    } catch (const std::exception& ex) {
        return "Error executing tool '" + name + "': " + ex.what();
    }
}

std::string AgentToolEngine::formatToolsForSystemPrompt() const {
    std::ostringstream ss;
    ss << "Available Autonomous Tools:\n";
    for (const auto& [_, tool] : tools_) {
        ss << "- " << tool.name << ": " << tool.description << "\n";
    }
    return ss.str();
}

void AgentToolEngine::registerDefaultTools() {
    // 1. Read File Tool
    ToolDefinition readFileTool;
    readFileTool.name = "read_file";
    readFileTool.description = "Read the text contents of a file at the given path";
    readFileTool.parameters = {{"path", "string", "Absolute or relative file path", true}};
    readFileTool.handler = [](const std::unordered_map<std::string, std::string>& args) -> std::string {
        auto it = args.find("path");
        if (it == args.end()) return "Error: Missing 'path' argument";
        std::ifstream file(it->second);
        if (!file.is_open()) return "Error: Could not open file " + it->second;
        std::ostringstream ss;
        ss << file.rdbuf();
        return ss.str();
    };
    registerTool(readFileTool);

    // 2. Write File Tool
    ToolDefinition writeFileTool;
    writeFileTool.name = "write_file";
    writeFileTool.description = "Write content to a file at the given path";
    writeFileTool.parameters = {
        {"path", "string", "Target file path", true},
        {"content", "string", "Content to write", true}
    };
    writeFileTool.handler = [](const std::unordered_map<std::string, std::string>& args) -> std::string {
        auto pathIt = args.find("path");
        auto contentIt = args.find("content");
        if (pathIt == args.end() || contentIt == args.end()) {
            return "Error: Missing 'path' or 'content' argument";
        }
        std::ofstream file(pathIt->second);
        if (!file.is_open()) return "Error: Could not open file for writing " + pathIt->second;
        file << contentIt->second;
        return "Successfully wrote " + std::to_string(contentIt->second.size()) + " bytes to " + pathIt->second;
    };
    registerTool(writeFileTool);

    // 3. List Directory Tool
    ToolDefinition listDirTool;
    listDirTool.name = "list_directory";
    listDirTool.description = "List all files and subdirectories inside a directory";
    listDirTool.parameters = {{"path", "string", "Directory path", true}};
    listDirTool.handler = [](const std::unordered_map<std::string, std::string>& args) -> std::string {
        auto pathIt = args.find("path");
        std::string dirPath = (pathIt != args.end()) ? pathIt->second : ".";
        std::ostringstream ss;
        if (!std::filesystem::exists(dirPath)) return "Error: Path does not exist: " + dirPath;
        for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
            ss << (entry.is_directory() ? "[DIR]  " : "[FILE] ") << entry.path().filename().string() << "\n";
        }
        return ss.str();
    };
    registerTool(listDirTool);

    // 4. Execute Terminal Command Tool
    ToolDefinition execCmdTool;
    execCmdTool.name = "execute_command";
    execCmdTool.description = "Execute a shell command and return stdout/stderr output";
    execCmdTool.parameters = {{"command", "string", "Command line to execute", true}};
    execCmdTool.handler = [](const std::unordered_map<std::string, std::string>& args) -> std::string {
        auto cmdIt = args.find("command");
        if (cmdIt == args.end()) return "Error: Missing 'command' argument";
        FILE* pipe = ::popen(cmdIt->second.c_str(), "r");
        if (!pipe) return "Error: Failed to run command " + cmdIt->second;
        std::array<char, 256> buffer;
        std::string result;
        while (::fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
        ::pclose(pipe);
        return result.empty() ? "(Command completed with no output)" : result;
    };
    registerTool(execCmdTool);
}

} // namespace nexus::core::ai
