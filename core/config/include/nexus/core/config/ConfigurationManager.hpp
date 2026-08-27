#pragma once

#include <filesystem>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace nexus::core::logging {
class Logger;
}

namespace nexus::core::config {

/// Thrown for malformed configuration files, failed validation, or
/// type-mismatched key access.
class ConfigurationError : public std::runtime_error {
public:
    explicit ConfigurationError(const std::string& message)
        : std::runtime_error(message) {}
};

/// Current schema version produced by this build. Files with an older
/// schemaVersion are migrated in-memory on load(); files with a newer
/// version cause load() to throw, since this build cannot understand them.
inline constexpr int kCurrentSchemaVersion = 1;

/// Loads, validates, migrates, and persists NexusAI's JSON configuration.
///
/// Keys use dot-separated paths (e.g. "app.name", "logging.level") mapped
/// internally onto nlohmann::json pointers. Environment variables of the
/// form NEXUS_SECTION_KEY override the corresponding "section.key" entry
/// at load time (e.g. NEXUS_APP_NAME overrides "app.name").
///
/// Thread-safe: all public methods are internally synchronized.
class ConfigurationManager final {
public:
    /// @param filePath Path to the JSON configuration file. It does not
    ///        need to exist yet — load() will create it from defaults.
    /// @param logger Optional logger for diagnostic messages. May be null.
    explicit ConfigurationManager(std::filesystem::path filePath,
                                   logging::Logger* logger = nullptr);

    /// Loads configuration from disk (creating it from defaults if
    /// missing), applies schema migrations, applies environment variable
    /// overrides, and validates the result.
    /// @throws ConfigurationError on malformed JSON, an unsupported
    ///         (future) schema version, or failed validation.
    void load();

    /// Persists the current in-memory configuration to disk atomically
    /// (write to a temp file, then rename).
    /// @throws ConfigurationError if the file cannot be written.
    void save() const;

    /// Discards in-memory state and re-runs load().
    void reload();

    /// Returns the value at `key`, or `defaultValue` if the key is absent.
    /// @throws ConfigurationError if the key is present but cannot be
    ///         converted to T.
    template <typename T>
    T get(std::string_view key, T defaultValue) const {
        std::scoped_lock lock(mutex_);
        const auto pointer = toJsonPointer(key);
        if (!data_.contains(pointer)) {
            return defaultValue;
        }
        try {
            return data_.at(pointer).get<T>();
        } catch (const nlohmann::json::exception& ex) {
            throw ConfigurationError("Config key '" + std::string(key) +
                                      "' could not be converted: " + ex.what());
        }
    }

    /// Sets `key` to `value` in memory. Call save() to persist.
    template <typename T>
    void set(std::string_view key, T value) {
        std::scoped_lock lock(mutex_);
        data_[toJsonPointer(key)] = std::move(value);
    }

    [[nodiscard]] bool contains(std::string_view key) const;
    [[nodiscard]] int schemaVersion() const;

    /// Returns the direct child keys of the object at `sectionKey` (e.g.
    /// "layouts" for {"layouts": {"a": ..., "b": ...}} returns {"a", "b"}).
    /// Empty if the section is absent or isn't a JSON object. Unlike get(),
    /// this doesn't require the caller to already know the key names.
    [[nodiscard]] std::vector<std::string> keysUnder(std::string_view sectionKey) const;

    /// Returns the entire current configuration as pretty-printed JSON, for
    /// read-only introspection (e.g. a developer-tools configuration
    /// viewer). Not intended for editing — use get()/set() for that.
    [[nodiscard]] std::string dumpPretty() const;

private:
    [[nodiscard]] static nlohmann::json::json_pointer toJsonPointer(std::string_view dottedKey);
    [[nodiscard]] static nlohmann::json defaultConfiguration();
    static void migrate(nlohmann::json& data, int fromVersion);
    static void applyEnvironmentOverrides(nlohmann::json& data);
    static void validate(const nlohmann::json& data);

    std::filesystem::path filePath_;
    logging::Logger* logger_;
    nlohmann::json data_;
    mutable std::mutex mutex_;
};

} // namespace nexus::core::config
