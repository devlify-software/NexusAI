#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"

QT_BEGIN_NAMESPACE
class QListWidget;
class QListWidgetItem;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Shows CommandRegistry's real execution history (most recent first).
/// Double-clicking an entry re-executes that command.
class RecentCommandsPanel final : public QWidget {
    Q_OBJECT

public:
    explicit RecentCommandsPanel(std::shared_ptr<core::commands::CommandRegistry> commands,
                                 QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onItemDoubleClicked(QListWidgetItem* item);

private:
    std::shared_ptr<core::commands::CommandRegistry> commands_;
    QListWidget* listWidget_ = nullptr;
};

} // namespace nexus::ui::shell
