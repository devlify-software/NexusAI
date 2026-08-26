#pragma once

#include <string>
#include <string_view>

namespace nexus::core::profile {

/// Derives 1-2 uppercase initials from a display name, for the avatar
/// fallback when no profile picture is set (e.g. "John Doe" -> "JD",
/// "Madonna" -> "M", empty/whitespace-only -> "?"). Pure string logic, no
/// Qt dependency, so it's testable without a QApplication.
[[nodiscard]] std::string computeInitials(std::string_view displayName);

} // namespace nexus::core::profile
