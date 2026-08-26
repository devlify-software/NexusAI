#pragma once

#include <functional>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace nexus::core::commands {

/// Thrown when registering a command whose id is already taken.
class DuplicateCommandError final : public std::runtime_error {
public:
    explicit DuplicateCommandError(const std::string& id)
        : std::runtime_error("Command already registered: " + id) {}
};

/// A single palette/menu-invokable action.
///
/// `action` must be non-empty (checked at registration time) since an
/// unrunnable command is a defect, not a valid state.
struct Command {
    std::string id;       ///< Stable, unique identifier (e.g. "view.toggleSidebar")
    std::string title;     ///< Human-readable label shown in the palette
    std::string category;  ///< Grouping shown alongside the title (e.g. "View")
    std::function<void()> action;
};

/// A ranked match returned by CommandRegistry::search().
struct CommandMatch {
    Command command;
    int score = 0;
};

/// One past invocation, most recent last in CommandRegistry::history().
struct CommandHistoryEntry {
    std::string id;
    std::string title;
};

/// Thread-safe registry of commands, searchable via a lightweight fuzzy
/// (subsequence) matcher — the same class of algorithm used by editor
/// command palettes: prefix and contiguous-substring matches rank above
/// scattered subsequence matches.
class CommandRegistry final {
public:
    /// @throws DuplicateCommandError if a command with this id already exists.
    /// @throws std::invalid_argument if id/title is empty or action is unset.
    void registerCommand(Command command);

    /// Removes a command by id. No-op if the id isn't registered.
    void unregisterCommand(std::string_view id);

    /// Executes the command's action.
    /// @throws std::out_of_range if id isn't registered.
    void execute(std::string_view id) const;

    [[nodiscard]] std::optional<Command> find(std::string_view id) const;

    /// Returns all registered commands, ordered by title.
    [[nodiscard]] std::vector<Command> all() const;

    /// Fuzzy-searches by title (case-insensitive). Empty query returns all
    /// commands ordered by title. Results are ordered by descending score,
    /// then by title.
    [[nodiscard]] std::vector<CommandMatch> search(std::string_view query) const;

    /// Past invocations of execute(), most recent last, capped at
    /// `maxHistoryEntries`. Cleared only by explicit clearHistory() calls.
    [[nodiscard]] std::vector<CommandHistoryEntry> history() const;
    void clearHistory();

private:
    static constexpr std::size_t kMaxHistoryEntries = 50;

    mutable std::mutex mutex_;
    std::vector<Command> commands_;
    mutable std::vector<CommandHistoryEntry> history_;
};

/// Scores `title` against `query` using case-insensitive subsequence
/// matching. Returns 0 if `query` is not a subsequence of `title`.
/// Exposed for unit testing independent of the registry.
[[nodiscard]] int scoreFuzzyMatch(std::string_view title, std::string_view query);

} // namespace nexus::core::commands
