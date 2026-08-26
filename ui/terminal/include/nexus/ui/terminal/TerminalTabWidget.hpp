#pragma once

#include <QWidget>

#include "nexus/core/terminal/TerminalSession.hpp"

QT_BEGIN_NAMESPACE
class QPlainTextEdit;
class QLineEdit;
QT_END_NAMESPACE

namespace nexus::ui::widgets {
class LoadingOverlay;
}

namespace nexus::ui::terminal {

/// One shell session: a scrollback output pane plus a single input line.
///
/// Note on command history/navigation: bash disables its own readline
/// line-editing (history search, Up/Down arrows) when its stdin isn't a
/// real TTY — which QProcess's pipe-based stdin isn't. So Up/Down history
/// navigation is implemented here, at the input QLineEdit level, backed by
/// TerminalSession::commandHistory() — it is not bash's own history
/// mechanism working through to this UI.
///
/// Shows a LoadingOverlay ("Starting shell…") until the shell process
/// actually reports started() — spawning a process is not instantaneous,
/// so this is a real wait being covered, not decoration.
class TerminalTabWidget final : public QWidget {
    Q_OBJECT

public:
    explicit TerminalTabWidget(QString workingDirectory, QWidget* parent = nullptr);

    [[nodiscard]] QString workingDirectory() const { return session_.workingDirectory(); }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onReturnPressed();
    void onOutput(const QString& text);
    void onError(const QString& text);
    void onFinished(int exitCode);
    void onSessionStarted();

private:
    void appendText(const QString& text, bool isError);
    void navigateHistory(int direction); // -1 = older, +1 = newer

    core::terminal::TerminalSession session_;
    QPlainTextEdit* output_ = nullptr;
    QLineEdit* input_ = nullptr;
    ui::widgets::LoadingOverlay* loadingOverlay_ = nullptr;
    int historyBrowseIndex_ = -1; // -1 == "not currently browsing history"
};

} // namespace nexus::ui::terminal
