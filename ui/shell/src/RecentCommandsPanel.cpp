#include "nexus/ui/shell/RecentCommandsPanel.hpp"

#include <QListWidget>
#include <QVBoxLayout>

namespace nexus::ui::shell {

RecentCommandsPanel::RecentCommandsPanel(std::shared_ptr<core::commands::CommandRegistry> commands,
                                         QWidget* parent)
    : QWidget(parent), commands_(std::move(commands)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    listWidget_ = new QListWidget(this);
    layout->addWidget(listWidget_);

    connect(listWidget_, &QListWidget::itemDoubleClicked, this,
           &RecentCommandsPanel::onItemDoubleClicked);

    refresh();
}

void RecentCommandsPanel::refresh() {
    listWidget_->clear();
    const auto history = commands_->history();
    for (auto it = history.rbegin(); it != history.rend(); ++it) {
        auto* item = new QListWidgetItem(QString::fromStdString(it->title), listWidget_);
        item->setData(Qt::UserRole, QString::fromStdString(it->id));
    }
    if (history.empty()) {
        const auto cmdCount = commands_->all().size();
        auto* placeholder = new QListWidgetItem(
            tr("%1 registered commands ready for execution (Press Ctrl+Shift+P to launch)").arg(cmdCount),
            listWidget_);
        placeholder->setFlags(Qt::NoItemFlags);
        placeholder->setForeground(QColor("#7DD3FC"));
    }
}

void RecentCommandsPanel::onItemDoubleClicked(QListWidgetItem* item) {
    const auto id = item->data(Qt::UserRole).toString();
    if (id.isEmpty()) {
        return;
    }
    commands_->execute(id.toStdString());
    refresh();
}

} // namespace nexus::ui::shell
