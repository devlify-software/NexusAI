#include "nexus/ui/shell/LogsPanel.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <QFile>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <deque>
#include <fstream>
#include <string>

namespace nexus::ui::shell {

LogsPanel::LogsPanel(std::shared_ptr<core::config::ConfigurationManager> config, QWidget* parent)
    : QWidget(parent), config_(std::move(config)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* toolbar = new QHBoxLayout();
    auto* refreshButton = new QPushButton(tr("Refresh"), this);
    toolbar->addWidget(new QLabel(tr("Application log (live tail)"), this));
    toolbar->addStretch(1);
    toolbar->addWidget(refreshButton);

    textEdit_ = new QPlainTextEdit(this);
    textEdit_->setReadOnly(true);
    textEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);
    textEdit_->setStyleSheet(
        "QPlainTextEdit { "
        "background-color: #040914; "
        "color: #7DD3FC; "
        "border: 1px solid #1B3B60; "
        "border-radius: 8px; "
        "font-family: 'JetBrains Mono', 'IBM Plex Mono', 'Consolas', monospace; "
        "font-size: 12px; "
        "padding: 10px; "
        "}"
    );

    layout->addLayout(toolbar);
    layout->addWidget(textEdit_, 1);

    connect(refreshButton, &QPushButton::clicked, this, &LogsPanel::refresh);

    auto* timer = new QTimer(this);
    timer->setInterval(2000);
    connect(timer, &QTimer::timeout, this, &LogsPanel::refresh);
    timer->start();

    refresh();
}

std::filesystem::path LogsPanel::currentLogFilePath() const {
    const auto directory = config_->get<std::string>("logging.directory", "logs");
    const auto appName = config_->get<std::string>("app.name", "NexusAI");

    std::filesystem::path bestPath;
    std::filesystem::file_time_type bestTime{};
    bool found = false;

    std::error_code ec;
    if (!std::filesystem::exists(directory, ec)) {
        return {};
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto filename = entry.path().filename().string();
        if (filename.rfind(appName, 0) != 0) {
            continue; // doesn't start with the app name
        }
        const auto writeTime = entry.last_write_time();
        if (!found || writeTime > bestTime) {
            bestTime = writeTime;
            bestPath = entry.path();
            found = true;
        }
    }

    return bestPath;
}

void LogsPanel::refresh() {
    const auto logPath = currentLogFilePath();
    if (logPath.empty()) {
        textEdit_->setPlainText(tr("No log file found yet."));
        return;
    }

    std::ifstream file(logPath);
    if (!file.is_open()) {
        textEdit_->setPlainText(tr("Unable to open log file: %1").arg(QString::fromStdString(logPath.string())));
        return;
    }

    std::deque<std::string> tail;
    std::string line;
    while (std::getline(file, line)) {
        tail.push_back(line);
        if (tail.size() > static_cast<std::size_t>(kMaxTailLines)) {
            tail.pop_front();
        }
    }

    QString content;
    for (const auto& tailLine : tail) {
        content += QString::fromStdString(tailLine) + '\n';
    }

    const bool wasAtBottom =
        textEdit_->verticalScrollBar()->value() == textEdit_->verticalScrollBar()->maximum();
    textEdit_->setPlainText(content);
    if (wasAtBottom) {
        textEdit_->verticalScrollBar()->setValue(textEdit_->verticalScrollBar()->maximum());
    }
}

} // namespace nexus::ui::shell
