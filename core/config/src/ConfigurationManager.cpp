#include "nexus/core/config/ConfigurationManager.hpp"

#include "nexus/core/logging/Logger.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>

namespace nexus::core::config {

using nlohmann::json;

ConfigurationManager::ConfigurationManager(std::filesystem::path filePath,
                                            logging::Logger* logger)
    : filePath_(std::move(filePath)), logger_(logger), data_(defaultConfiguration()) {}

json::json_pointer ConfigurationManager::toJsonPointer(std::string_view dottedKey) {
    std::string pointer;
    pointer.reserve(dottedKey.size() + 1);
    pointer.push_back('/');
    for (char c : dottedKey) {
        pointer.push_back(c == '.' ? '/' : c);
    }
    return json::json_pointer(pointer);
}

json ConfigurationManager::defaultConfiguration() {
    return json{
        {"schemaVersion", kCurrentSchemaVersion},
        {"app", {
            {"name", "NexusAI"},
            {"environment", "development"}
        }},
        {"logging", {
            {"level", "info"},
            {"directory", "logs"},
            {"maxFiles", 14}
        }},
        {"database", {
            {"path", "data/nexus.db"},
            {"poolSize", 4}
        }},
        {"ui", {
            {"theme", "dark"}
        }}
    };
}

void ConfigurationManager::migrate(json& data, int fromVersion) {
    // Sequential migrations. Each step advances the document by exactly one
    // schema version so intermediate versions are never skipped.
    if (fromVersion < 1) {
        // v0 -> v1: "ui" section was introduced; backfill it if absent.
        if (!data.contains("ui")) {
            data["ui"] = json{{"theme", "dark"}};
        }
        data["schemaVersion"] = 1;
    }
}

void ConfigurationManager::applyEnvironmentOverrides(json& data) {
    // Walk every leaf at "section.key" and check for NEXUS_SECTION_KEY.
    if (!data.is_object()) {
        return;
    }
    for (auto sectionIt = data.begin(); sectionIt != data.end(); ++sectionIt) {
        if (!sectionIt.value().is_object()) {
            continue;
        }
        for (auto keyIt = sectionIt.value().begin(); keyIt != sectionIt.value().end(); ++keyIt) {
            std::string envName = "NEXUS_" + sectionIt.key() + "_" + keyIt.key();
            std::transform(envName.begin(), envName.end(), envName.begin(),
                           [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

            if (const char* envValue = std::getenv(envName.c_str())) {
                // Preserve the existing value's JSON type where possible.
                if (keyIt.value().is_number_integer()) {
                    keyIt.value() = std::atoll(envValue);
                } else if (keyIt.value().is_boolean()) {
                    std::string v(envValue);
                    std::transform(v.begin(), v.end(), v.begin(),
                                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    keyIt.value() = (v == "1" || v == "true" || v == "yes");
                } else {
                    keyIt.value() = std::string(envValue);
                }
            }
        }
    }
}

void ConfigurationManager::validate(const json& data) {
    std::ostringstream missing;
    bool ok = true;

    auto requireSection = [&](const char* section) {
        if (!data.contains(section)) {
            ok = false;
            missing << "missing section '" << section << "'; ";
        }
    };

    requireSection("app");
    requireSection("logging");
    requireSection("database");

    if (data.contains("logging") && data.at("logging").contains("level")) {
        static const std::array<std::string_view, 6> validLevels{
            "trace", "debug", "info", "warn", "error", "critical"};
        const auto levelValue = data.at("logging").at("level").get<std::string>();
        if (std::find(validLevels.begin(), validLevels.end(), levelValue) == validLevels.end()) {
            ok = false;
            missing << "logging.level '" << levelValue << "' is not a recognized level; ";
        }
    }

    if (!ok) {
        throw ConfigurationError("Configuration validation failed: " + missing.str());
    }
}

void ConfigurationManager::load() {
    std::scoped_lock lock(mutex_);

    if (!std::filesystem::exists(filePath_)) {
        if (filePath_.has_parent_path()) {
            std::filesystem::create_directories(filePath_.parent_path());
        }
        data_ = defaultConfiguration();
    } else {
        std::ifstream input(filePath_);
        if (!input.is_open()) {
            throw ConfigurationError("Unable to open configuration file: " + filePath_.string());
        }
        try {
            input >> data_;
        } catch (const json::parse_error& ex) {
            throw ConfigurationError("Malformed configuration JSON in " + filePath_.string() +
                                      ": " + ex.what());
        }
    }

    const int fileVersion = data_.value("schemaVersion", 0);
    if (fileVersion > kCurrentSchemaVersion) {
        throw ConfigurationError(
            "Configuration file schema version " + std::to_string(fileVersion) +
            " is newer than this build supports (" + std::to_string(kCurrentSchemaVersion) + ")");
    }
    if (fileVersion < kCurrentSchemaVersion) {
        if (logger_) {
            logger_->info("Migrating configuration from schema v" + std::to_string(fileVersion) +
                           " to v" + std::to_string(kCurrentSchemaVersion));
        }
        migrate(data_, fileVersion);
    }

    applyEnvironmentOverrides(data_);
    validate(data_);
}

void ConfigurationManager::save() const {
    std::scoped_lock lock(mutex_);

    if (filePath_.has_parent_path()) {
        std::filesystem::create_directories(filePath_.parent_path());
    }

    // Write atomically: temp file in the same directory, then rename.
    std::random_device rd;
    const auto tempPath = filePath_.string() + ".tmp" + std::to_string(rd());

    {
        std::ofstream output(tempPath);
        if (!output.is_open()) {
            throw ConfigurationError("Unable to write configuration temp file: " + tempPath);
        }
        output << data_.dump(4);
    }

    std::error_code ec;
    std::filesystem::rename(tempPath, filePath_, ec);
    if (ec) {
        std::filesystem::remove(tempPath);
        throw ConfigurationError("Unable to persist configuration file: " + ec.message());
    }
}

void ConfigurationManager::reload() {
    load();
}

bool ConfigurationManager::contains(std::string_view key) const {
    std::scoped_lock lock(mutex_);
    return data_.contains(toJsonPointer(key));
}

int ConfigurationManager::schemaVersion() const {
    std::scoped_lock lock(mutex_);
    return data_.value("schemaVersion", 0);
}

std::vector<std::string> ConfigurationManager::keysUnder(std::string_view sectionKey) const {
    std::scoped_lock lock(mutex_);
    const auto pointer = toJsonPointer(sectionKey);
    if (!data_.contains(pointer)) {
        return {};
    }
    const auto& section = data_.at(pointer);
    if (!section.is_object()) {
        return {};
    }
    std::vector<std::string> keys;
    keys.reserve(section.size());
    for (auto it = section.begin(); it != section.end(); ++it) {
        keys.push_back(it.key());
    }
    return keys;
}

std::string ConfigurationManager::dumpPretty() const {
    std::scoped_lock lock(mutex_);
    return data_.dump(4);
}

} // namespace nexus::core::config
