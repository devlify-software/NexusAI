#pragma once

#include <string>
#include <string_view>

namespace nexus::core::terminal {

/// Removes ANSI/VT100 escape sequences (color codes, cursor movement,
/// etc.) from `text`. This workspace displays process output in a plain
/// scrollback pane rather than a full VT100 emulator, so escape sequences
/// would otherwise show up as visible garbage; stripping them is the
/// deliberate tradeoff (no color rendering, but clean readable text).
[[nodiscard]] std::string stripAnsiEscapeCodes(std::string_view text);

} // namespace nexus::core::terminal
