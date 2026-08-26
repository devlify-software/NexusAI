#pragma once

#include <QPoint>
#include <QWidget>

#include <memory>

namespace nexus::core::config {
class ConfigurationManager;
}

QT_BEGIN_NAMESPACE
class QTabWidget;
QT_END_NAMESPACE

namespace nexus::ui::terminal {

/// The "Terminal" workspace: a tabbed set of shell sessions (see
/// core::terminal::TerminalSession — this is a command runner via
/// QProcess, not a full PTY-backed VT100 terminal emulator; see that
/// class's doc comment for the precise capability boundary).
///
/// "Session restore" here means restoring the *set of tabs and their
/// working directories* on next launch — not resuming a live shell
/// process, which isn't meaningfully possible across an application
/// restart for any terminal, real or otherwise.
class TerminalWorkspace final : public QWidget {
    Q_OBJECT

public:
    explicit TerminalWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                               QWidget* parent = nullptr);
    ~TerminalWorkspace() override;

private slots:
    void onNewTabRequested();
    void onTabCloseRequested(int index);
    void onTabContextMenuRequested(const QPoint& pos);

private:
    void addTab(const QString& workingDirectory);
    void persistTabDirectories();
    void restoreTabsFromConfig();
    void renameTab(int index);
    void duplicateTab(int index);

    std::shared_ptr<core::config::ConfigurationManager> config_;
    QTabWidget* tabs_ = nullptr;
};

} // namespace nexus::ui::terminal
