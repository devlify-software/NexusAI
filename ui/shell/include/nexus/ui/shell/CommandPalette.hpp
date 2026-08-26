#pragma once

#include <QDialog>

#include "nexus/core/commands/CommandRegistry.hpp"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Global command palette (Ctrl+Shift+P). Searches CommandRegistry with
/// fuzzy matching as the user types; Enter or double-click executes the
/// selected command and closes the dialog. Up/Down move the selection even
/// though the QLineEdit has focus.
class CommandPalette final : public QDialog {
    Q_OBJECT

public:
    explicit CommandPalette(core::commands::CommandRegistry& registry,
                            QWidget* parent = nullptr);

    /// Clears the search field, repopulates from the registry, and shows
    /// the dialog centered on its parent.
    void openPalette();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onQueryChanged(const QString& text);
    void onActivated();

private:
    void runSelected();
    void refreshResults(const QString& query);

    core::commands::CommandRegistry& registry_;
    QLineEdit* queryField_ = nullptr;
    QListWidget* resultsList_ = nullptr;
};

} // namespace nexus::ui::shell
