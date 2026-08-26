#include "nexus/core/terminal/AnsiUtils.hpp"

namespace nexus::core::terminal {

namespace {
constexpr char kEsc = '\x1B';
constexpr char kBel = '\x07';
} // namespace

std::string stripAnsiEscapeCodes(std::string_view text) {
    std::string result;
    result.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size()) {
        if (text[i] != kEsc) {
            result.push_back(text[i]);
            ++i;
            continue;
        }

        // CSI sequences: ESC [ ... <final byte in 0x40-0x7E>
        if (i + 1 < text.size() && text[i + 1] == '[') {
            std::size_t j = i + 2;
            while (j < text.size() && !(text[j] >= 0x40 && text[j] <= 0x7E)) {
                ++j;
            }
            i = (j < text.size()) ? j + 1 : text.size();
            continue;
        }

        // OSC sequences: ESC ] ... terminated by BEL or by ESC followed
        // by a backslash.
        if (i + 1 < text.size() && text[i + 1] == ']') {
            std::size_t j = i + 2;
            while (j < text.size() && text[j] != kBel &&
                  !(text[j] == kEsc && j + 1 < text.size() && text[j + 1] == '\\')) {
                ++j;
            }
            if (j < text.size() && text[j] == kBel) {
                i = j + 1;
            } else if (j + 1 < text.size()) {
                i = j + 2;
            } else {
                i = text.size();
            }
            continue;
        }

        // Simple two-byte escape (e.g. ESC followed by a single char).
        i += 2;
    }

    return result;
}

} // namespace nexus::core::terminal
