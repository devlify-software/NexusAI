#include "nexus/core/logging/Logger.hpp"

#include <spdlog/sinks/daily_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <utility>
#include <vector>

namespace nexus::core::logging {

namespace {

spdlog::level::level_enum toSpdlogLevel(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace:    return spdlog::level::trace;
        case LogLevel::Debug:    return spdlog::level::debug;
        case LogLevel::Info:     return spdlog::level::info;
        case LogLevel::Warn:     return spdlog::level::warn;
        case LogLevel::Error:    return spdlog::level::err;
        case LogLevel::Critical: return spdlog::level::critical;
    }
    return spdlog::level::info;
}

} // namespace

Logger::Logger(LoggerConfig config) : config_(std::move(config)) {
    try {
        std::filesystem::create_directories(config_.logDirectory);

        std::vector<spdlog::sink_ptr> sinks;

        if (config_.consoleOutput) {
            auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            sinks.push_back(consoleSink);
        }

        const auto logFilePath = config_.logDirectory / (config_.appName + ".log");
        auto fileSink = std::make_shared<spdlog::sinks::daily_file_sink_mt>(
            logFilePath.string(), /*rotation_hour=*/0, /*rotation_minute=*/0,
            config_.truncateExisting, static_cast<uint16_t>(config_.maxFiles));
        sinks.push_back(fileSink);

        logger_ = std::make_shared<spdlog::logger>(config_.appName, sinks.begin(), sinks.end());
        logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%^%l%$] [tid %t] %v");
        logger_->set_level(toSpdlogLevel(config_.level));
        logger_->flush_on(spdlog::level::warn);
    } catch (const std::exception& ex) {
        throw LoggingInitializationError(
            std::string("Failed to initialize logging subsystem: ") + ex.what());
    }
}

Logger::~Logger() {
    if (logger_) {
        logger_->flush();
    }
}

Logger::Logger(Logger&& other) noexcept
    : config_(std::move(other.config_)), logger_(std::move(other.logger_)) {}

Logger& Logger::operator=(Logger&& other) noexcept {
    if (this != &other) {
        if (logger_) {
            logger_->flush();
        }
        config_ = std::move(other.config_);
        logger_ = std::move(other.logger_);
    }
    return *this;
}

void Logger::setLevel(LogLevel level) {
    config_.level = level;
    if (logger_) {
        logger_->set_level(toSpdlogLevel(level));
    }
}

LogLevel Logger::level() const noexcept {
    return config_.level;
}

void Logger::log(LogLevel level, std::string_view message, std::source_location location) {
    if (!logger_) {
        return;
    }
    logger_->log(toSpdlogLevel(level), "{}:{} [{}] {}", location.file_name(),
                 location.line(), location.function_name(), message);
}

void Logger::trace(std::string_view message, std::source_location location) {
    log(LogLevel::Trace, message, location);
}

void Logger::debug(std::string_view message, std::source_location location) {
    log(LogLevel::Debug, message, location);
}

void Logger::info(std::string_view message, std::source_location location) {
    log(LogLevel::Info, message, location);
}

void Logger::warn(std::string_view message, std::source_location location) {
    log(LogLevel::Warn, message, location);
}

void Logger::error(std::string_view message, std::source_location location) {
    log(LogLevel::Error, message, location);
}

void Logger::critical(std::string_view message, std::source_location location) {
    log(LogLevel::Critical, message, location);
}

Logger::ScopedTimer::ScopedTimer(Logger& owner, std::string label,
                                  std::source_location location)
    : owner_(&owner),
      label_(std::move(label)),
      location_(location),
      start_(std::chrono::steady_clock::now()) {}

Logger::ScopedTimer::~ScopedTimer() {
    const auto elapsed = std::chrono::steady_clock::now() - start_;
    const auto elapsedMs =
        std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(elapsed).count();
    owner_->log(LogLevel::Debug,
                label_ + " took " + std::to_string(elapsedMs) + " ms", location_);
}

Logger::ScopedTimer Logger::timeScope(std::string label, std::source_location location) {
    return ScopedTimer(*this, std::move(label), location);
}

} // namespace nexus::core::logging
