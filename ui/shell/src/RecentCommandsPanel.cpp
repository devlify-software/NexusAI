#include "nexus/ui/shell/RecentCommandsPanel.hpp"

#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

namespace nexus::ui::shell {

RecentCommandsPanel::RecentCommandsPanel(std::shared_ptr<core::commands::CommandRegistry> commands,
                                         QWidget* parent)
    : QWidget(parent), commands_(std::move(commands)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(6);

    auto* topRow = new QHBoxLayout();
    auto* clearBtn = new QPushButton(tr("Clear History"), this);
    clearBtn->setToolTip(tr("Clear recent command activity execution log"));
    clearBtn->setStyleSheet("padding: 3px 8px; font-size: 11px;");
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        if (commands_) {
            commands_->clearHistory();
            refresh();
        }
    });
    topRow->addStretch(1);
    topRow->addWidget(clearBtn);

    listWidget_ = new QListWidget(this);

    layout->addLayout(topRow);
    layout->addWidget(listWidget_, 1);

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
