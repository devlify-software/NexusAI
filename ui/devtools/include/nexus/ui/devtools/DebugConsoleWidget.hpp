#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
QT_END_NAMESPACE

namespace nexus::ui::devtools {

/// A developer console over the real CommandRegistry: type to fuzzy-search
/// registered commands, select one, and run it — with the outcome (or any
/// exception it threw) logged. This runs actual application commands, not
/// a simulated/sandboxed script language.
class DebugConsoleWidget final : public QWidget {
    Q_OBJECT

public:
    explicit DebugConsoleWidget(std::shared_ptr<core::commands::CommandRegistry> commands,
                                QWidget* parent = nullptr);

private slots:
    void onQueryChanged(const QString& text);
    void onRunSelected();

private:
    void log(const QString& line);

    std::shared_ptr<core::commands::CommandRegistry> commands_;
    QLineEdit* queryField_ = nullptr;
    QListWidget* resultsList_ = nullptr;
    QPlainTextEdit* outputLog_ = nullptr;
};

} // namespace nexus::ui::devtools
