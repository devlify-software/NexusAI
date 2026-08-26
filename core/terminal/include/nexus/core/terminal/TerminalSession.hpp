#pragma once

#include <QObject>
#include <QProcess>
#include <QString>

#include <vector>

namespace nexus::core::terminal {

/// Runs an interactive shell as a child process and exposes its I/O as Qt
/// signals. This is a command-runner, not a full terminal emulator: there
/// is no pseudo-terminal (PTY) allocation, so programs that require a real
/// TTY (readline prompts with line editing, full-screen curses UIs like
/// `top` or `vim`) will not behave correctly — simple command execution
/// with captured stdout/stderr works well, which is the intended use case
/// here. ANSI escape sequences in the output are stripped
/// (`AnsiUtils::stripAnsiEscapeCodes`) rather than rendered, since display
/// is a plain scrollback pane, not a VT100 emulator.
class TerminalSession final : public QObject {
    Q_OBJECT

public:
    explicit TerminalSession(QString workingDirectory, QObject* parent = nullptr);
    ~TerminalSession() override;

    /// Launches the platform shell (the SHELL environment variable on
    /// Unix-like systems, defaulting to /bin/bash; cmd.exe on Windows).
    void start();

    /// Writes `text` + a newline to the shell's stdin, and records it in
    /// commandHistory().
    void sendInput(const QString& text);

    /// Sends an interrupt to the shell process itself (SIGINT on Unix-like
    /// systems, via `kill(pid, SIGINT)`). This interrupts the *shell's own*
    /// blocking operations (e.g. its `read` builtin) — it does NOT reach a
    /// separate foreground child process the shell has spawned (e.g. a
    /// running `sleep` or `find`), since that would require signaling the
    /// whole process group, which needs session/pgid setup this class does
    /// not perform. That's a real, narrower capability than a real
    /// terminal's Ctrl+C, not a hidden gap.  On Windows, QProcess has no
    /// interrupt primitive at all, so this falls back to terminate().
    void interrupt();

    /// Terminates the shell process entirely.
    void terminate();

    [[nodiscard]] bool isRunning() const;
    [[nodiscard]] QString workingDirectory() const { return workingDirectory_; }

    /// Every line previously passed to sendInput(), oldest first.
    [[nodiscard]] std::vector<QString> commandHistory() const { return history_; }

signals:
    void outputReceived(QString text);
    void errorReceived(QString text);
    void started();
    void finished(int exitCode);

private slots:
    void onReadyReadStandardOutput();
    void onReadyReadStandardError();
    void onProcessFinished(int exitCode, QProcess::ExitStatus status);

private:
    QProcess* process_;
    QString workingDirectory_;
    std::vector<QString> history_;
};

} // namespace nexus::core::terminal
