#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>

namespace spdlog {
class logger;
}

namespace nexus::core::logging {

/// Severity levels supported by the logging subsystem.
enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Critical
};

/// Thrown when the logging subsystem fails to initialize (e.g. the log
/// directory cannot be created, or the underlying sink cannot be opened).
class LoggingInitializationError : public std::runtime_error {
public:
    explicit LoggingInitializationError(const std::string& message)
        : std::runtime_error(message) {}
};

/// Configuration for a Logger instance.
struct LoggerConfig {
    std::string appName = "NexusAI";
    std::filesystem::path logDirectory = "logs";
    LogLevel level = LogLevel::Info;
    std::size_t maxFileSizeBytes = 10 * 1024 * 1024; // 10 MiB
    std::size_t maxFiles = 14;                       // 2 weeks of daily rotation
    bool consoleOutput = true;
    bool truncateExisting = false;
};

/// Enterprise logging facility wrapping spdlog with console + daily rotating
/// file sinks, source-location capture, and scoped performance timing.
///
/// Not copyable (owns a live spdlog sink chain); movable.
class Logger final {
public:
    /// Constructs the logger and eagerly opens its sinks.
    /// @throws LoggingInitializationError if the log directory or sinks
    ///         cannot be created.
    explicit Logger(LoggerConfig config);

    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&& other) noexcept;
    Logger& operator=(Logger&& other) noexcept;

    void setLevel(LogLevel level);
    [[nodiscard]] LogLevel level() const noexcept;

    void log(LogLevel level, std::string_view message,
              std::source_location location = std::source_location::current());

    void trace(std::string_view message,
               std::source_location location = std::source_location::current());
    void debug(std::string_view message,
               std::source_location location = std::source_location::current());
    void info(std::string_view message,
              std::source_location location = std::source_location::current());
    void warn(std::string_view message,
              std::source_location location = std::source_location::current());
    void error(std::string_view message,
               std::source_location location = std::source_location::current());
    void critical(std::string_view message,
                  std::source_location location = std::source_location::current());

    /// RAII scoped timer that logs elapsed wall-clock time (Debug level)
    /// when it goes out of scope. Use via Logger::timeScope().
    class ScopedTimer final {
    public:
        ScopedTimer(Logger& owner, std::string label,
                    std::source_location location);
        ~ScopedTimer();

        ScopedTimer(const ScopedTimer&) = delete;
        ScopedTimer& operator=(const ScopedTimer&) = delete;
        ScopedTimer(ScopedTimer&&) noexcept = default;
        ScopedTimer& operator=(ScopedTimer&&) noexcept = default;

    private:
        Logger* owner_;
        std::string label_;
        std::source_location location_;
        std::chrono::steady_clock::time_point start_;
    };

    [[nodiscard]] ScopedTimer timeScope(
        std::string label,
        std::source_location location = std::source_location::current());

private:
    LoggerConfig config_;
    std::shared_ptr<spdlog::logger> logger_;
};

} // namespace nexus::core::logging
