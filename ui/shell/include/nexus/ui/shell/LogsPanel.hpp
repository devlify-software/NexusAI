#pragma once

#include <QWidget>

#include <filesystem>
#include <memory>

namespace nexus::core::config {
class ConfigurationManager;
}

QT_BEGIN_NAMESPACE
class QPlainTextEdit;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Displays the tail of the application's current log file, refreshed on a
/// timer. Reads the real file spdlog is writing to (via "logging.directory"
/// / "app.name" in config) — not a mock feed.
class LogsPanel final : public QWidget {
    Q_OBJECT

public:
    explicit LogsPanel(std::shared_ptr<core::config::ConfigurationManager> config,
                       QWidget* parent = nullptr);

private slots:
    void refresh();

private:
    [[nodiscard]] std::filesystem::path currentLogFilePath() const;

    std::shared_ptr<core::config::ConfigurationManager> config_;
    QPlainTextEdit* textEdit_ = nullptr;

    static constexpr int kMaxTailLines = 300;
};

} // namespace nexus::ui::shell
