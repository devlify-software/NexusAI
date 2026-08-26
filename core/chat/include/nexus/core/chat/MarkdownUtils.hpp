#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace nexus::core::chat {

/// Finds the last ``` fenced code block in `markdown` and returns its
/// content (the language tag on the opening fence, if any, is excluded).
/// Returns std::nullopt if there is no complete fenced block.
///
/// This is intentionally simple string scanning rather than a full
/// Markdown/CommonMark parser — sufficient for "copy the code the
/// assistant just gave me", not a general document parser.
[[nodiscard]] std::optional<std::string> extractLastCodeBlock(std::string_view markdown);

} // namespace nexus::core::chat
