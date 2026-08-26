#include "nexus/core/terminal/TerminalSession.hpp"

#include "nexus/core/terminal/AnsiUtils.hpp"

#include <QStringList>

#if defined(Q_OS_UNIX)
#include <csignal>
#include <unistd.h>
#endif

namespace nexus::core::terminal {

TerminalSession::TerminalSession(QString workingDirectory, QObject* parent)
    : QObject(parent), process_(new QProcess(this)), workingDirectory_(std::move(workingDirectory)) {
    if (!workingDirectory_.isEmpty()) {
        process_->setWorkingDirectory(workingDirectory_);
    }
    process_->setProcessChannelMode(QProcess::SeparateChannels);

    connect(process_, &QProcess::readyReadStandardOutput, this,
           &TerminalSession::onReadyReadStandardOutput);
    connect(process_, &QProcess::readyReadStandardError, this,
           &TerminalSession::onReadyReadStandardError);
    connect(process_, &QProcess::finished, this, &TerminalSession::onProcessFinished);
}

TerminalSession::~TerminalSession() {
    if (isRunning()) {
        terminate();
        process_->waitForFinished(1000);
    }
}

void TerminalSession::start() {
#if defined(Q_OS_WIN)
    const QString program = "cmd.exe";
    const QStringList args;
#else
    QString shell = qEnvironmentVariable("SHELL");
    if (shell.isEmpty()) {
        shell = "/bin/bash";
    }
    const QString program = shell;
    const QStringList args{"-i"};
#endif

    process_->start(program, args);
    if (process_->waitForStarted(3000)) {
        emit started();
    }
}

void TerminalSession::sendInput(const QString& text) {
    history_.push_back(text);
    if (process_->state() == QProcess::Running) {
        process_->write((text + "\n").toUtf8());
    }
}

void TerminalSession::interrupt() {
#if defined(Q_OS_UNIX)
    if (isRunning()) {
        ::kill(static_cast<pid_t>(process_->processId()), SIGINT);
    }
#else
    // QProcess has no interrupt primitive on Windows; falling back to a
    // full terminate is a real behavioral difference from Ctrl+C, not
    // something this class can paper over.
    terminate();
#endif
}

void TerminalSession::terminate() {
    if (!isRunning()) {
        return;
    }
    process_->terminate();
    if (!process_->waitForFinished(1000)) {
        process_->kill();
    }
}

bool TerminalSession::isRunning() const {
    return process_->state() != QProcess::NotRunning;
}

void TerminalSession::onReadyReadStandardOutput() {
    const auto raw = QString::fromUtf8(process_->readAllStandardOutput()).toStdString();
    emit outputReceived(QString::fromStdString(stripAnsiEscapeCodes(raw)));
}

void TerminalSession::onReadyReadStandardError() {
    const auto raw = QString::fromUtf8(process_->readAllStandardError()).toStdString();
    emit errorReceived(QString::fromStdString(stripAnsiEscapeCodes(raw)));
}

void TerminalSession::onProcessFinished(int exitCode, QProcess::ExitStatus /*status*/) {
    emit finished(exitCode);
}

} // namespace nexus::core::terminal
