#include "nexus/core/profile/Initials.hpp"

#include <cctype>
#include <sstream>

namespace nexus::core::profile {

std::string computeInitials(std::string_view displayName) {
    std::istringstream stream{std::string(displayName)};
    std::string firstWord;
    std::string secondWord;
    stream >> firstWord;
    stream >> secondWord;

    if (firstWord.empty()) {
        return "?";
    }

    std::string initials;
    initials.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(firstWord.front()))));
    if (!secondWord.empty()) {
        initials.push_back(
            static_cast<char>(std::toupper(static_cast<unsigned char>(secondWord.front()))));
    }
    return initials;
}

} // namespace nexus::core::profile
