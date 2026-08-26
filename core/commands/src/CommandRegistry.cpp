#include "nexus/core/commands/CommandRegistry.hpp"

#include <algorithm>
#include <cctype>

namespace nexus::core::commands {

namespace {

std::string toLower(std::string_view s) {
    std::string result(s);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

} // namespace

int scoreFuzzyMatch(std::string_view titleView, std::string_view queryView) {
    if (queryView.empty()) {
        return 1;
    }

    const std::string title = toLower(titleView);
    const std::string query = toLower(queryView);

    if (title == query) {
        return 1000;
    }
    if (title.rfind(query, 0) == 0) { // prefix
        return 850 - static_cast<int>(title.size() - query.size());
    }
    if (const auto pos = title.find(query); pos != std::string::npos) {
        return 650 - static_cast<int>(pos); // earlier substring match scores higher
    }

    // Subsequence match: every query character must appear in order.
    std::size_t titleIndex = 0;
    std::size_t firstMatch = std::string::npos;
    std::size_t lastMatch = 0;
    int contiguousRuns = 0;
    bool previousMatched = false;

    for (char queryChar : query) {
        bool matchedThisChar = false;
        while (titleIndex < title.size()) {
            if (title[titleIndex] == queryChar) {
                if (firstMatch == std::string::npos) {
                    firstMatch = titleIndex;
                }
                lastMatch = titleIndex;
                if (!previousMatched) {
                    ++contiguousRuns;
                }
                previousMatched = true;
                matchedThisChar = true;
                ++titleIndex;
                break;
            }
            ++titleIndex;
            previousMatched = false;
        }
        if (!matchedThisChar) {
            return 0; // query is not a subsequence of title
        }
    }

    const auto span = static_cast<int>(lastMatch - firstMatch + 1);
    const int compactnessBonus = std::max(0, 40 - span);
    const int fragmentationPenalty = contiguousRuns * 3;
    return std::max(1, 100 + compactnessBonus - fragmentationPenalty);
}

void CommandRegistry::registerCommand(Command command) {
    if (command.id.empty()) {
        throw std::invalid_argument("Command id must not be empty");
    }
    if (command.title.empty()) {
        throw std::invalid_argument("Command title must not be empty");
    }
    if (!command.action) {
        throw std::invalid_argument("Command '" + command.id + "' has no action");
    }

    std::scoped_lock lock(mutex_);
    const bool exists = std::any_of(commands_.begin(), commands_.end(),
                                    [&](const Command& c) { return c.id == command.id; });
    if (exists) {
        throw DuplicateCommandError(command.id);
    }
    commands_.push_back(std::move(command));
}

void CommandRegistry::unregisterCommand(std::string_view id) {
    std::scoped_lock lock(mutex_);
    std::erase_if(commands_, [&](const Command& c) { return c.id == id; });
}

void CommandRegistry::execute(std::string_view id) const {
    std::function<void()> action;
    std::string title;
    {
        std::scoped_lock lock(mutex_);
        auto it = std::find_if(commands_.begin(), commands_.end(),
                               [&](const Command& c) { return c.id == id; });
        if (it == commands_.end()) {
            throw std::out_of_range("No command registered with id: " + std::string(id));
        }
        action = it->action;
        title = it->title;

        history_.push_back(CommandHistoryEntry{std::string(id), title});
        if (history_.size() > kMaxHistoryEntries) {
            history_.erase(history_.begin());
        }
    }
    // Invoked outside the lock: a command's action may itself call back
    // into this registry (e.g. execute another command), which would
    // deadlock on a non-recursive mutex if we held it here.
    action();
}

std::vector<CommandHistoryEntry> CommandRegistry::history() const {
    std::scoped_lock lock(mutex_);
    return history_;
}

void CommandRegistry::clearHistory() {
    std::scoped_lock lock(mutex_);
    history_.clear();
}

std::optional<Command> CommandRegistry::find(std::string_view id) const {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(commands_.begin(), commands_.end(),
                           [&](const Command& c) { return c.id == id; });
    if (it == commands_.end()) {
        return std::nullopt;
    }
    return *it;
}

std::vector<Command> CommandRegistry::all() const {
    std::scoped_lock lock(mutex_);
    std::vector<Command> result = commands_;
    std::sort(result.begin(), result.end(),
             [](const Command& a, const Command& b) { return a.title < b.title; });
    return result;
}

std::vector<CommandMatch> CommandRegistry::search(std::string_view query) const {
    std::scoped_lock lock(mutex_);
    std::vector<CommandMatch> matches;
    matches.reserve(commands_.size());

    for (const auto& command : commands_) {
        const int score = scoreFuzzyMatch(command.title, query);
        if (score > 0) {
            matches.push_back(CommandMatch{command, score});
        }
    }

    std::sort(matches.begin(), matches.end(), [](const CommandMatch& a, const CommandMatch& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.command.title < b.command.title;
    });

    return matches;
}

} // namespace nexus::core::commands
