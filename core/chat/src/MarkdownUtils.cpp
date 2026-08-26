#include "nexus/core/chat/MarkdownUtils.hpp"

#include <vector>

namespace nexus::core::chat {

std::optional<std::string> extractLastCodeBlock(std::string_view markdown) {
    constexpr std::string_view fence = "```";

    std::vector<std::size_t> fencePositions;
    std::size_t searchFrom = 0;
    while (true) {
        const auto pos = markdown.find(fence, searchFrom);
        if (pos == std::string_view::npos) {
            break;
        }
        fencePositions.push_back(pos);
        searchFrom = pos + fence.size();
    }

    if (fencePositions.size() < 2) {
        return std::nullopt;
    }

    const std::size_t pairCount = fencePositions.size() / 2;
    const std::size_t openPos = fencePositions[2 * (pairCount - 1)];
    const std::size_t closePos = fencePositions[2 * (pairCount - 1) + 1];

    // Per fenced-code-block syntax: the rest of the opening fence's line is
    // an "info string" (e.g. a language tag) and is not part of the code.
    const std::size_t afterOpenFence = openPos + fence.size();
    const auto infoStringEnd = markdown.find('\n', afterOpenFence);

    std::size_t bodyStart = afterOpenFence;
    if (infoStringEnd != std::string_view::npos && infoStringEnd < closePos) {
        bodyStart = infoStringEnd + 1;
    }

    if (bodyStart >= closePos) {
        return std::string{}; // empty code block
    }

    std::string_view body = markdown.substr(bodyStart, closePos - bodyStart);
    // Trim a single trailing newline directly before the closing fence.
    if (!body.empty() && body.back() == '\n') {
        body.remove_suffix(1);
    }

    return std::string(body);
}

} // namespace nexus::core::chat
