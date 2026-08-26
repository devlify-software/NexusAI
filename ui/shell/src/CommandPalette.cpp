#include "nexus/ui/shell/CommandPalette.hpp"

#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace nexus::ui::shell {

using core::commands::CommandRegistry;

CommandPalette::CommandPalette(CommandRegistry& registry, QWidget* parent)
    : QDialog(parent), registry_(registry) {
    setWindowTitle("Command Palette");
    setModal(true);
    setMinimumWidth(520);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    queryField_ = new QLineEdit(this);
    queryField_->setPlaceholderText("Type a command…");
    queryField_->setAccessibleName("Command search");
    queryField_->installEventFilter(this);

    resultsList_ = new QListWidget(this);
    resultsList_->setMinimumHeight(320);
    resultsList_->setAccessibleName("Command results");

    layout->addWidget(queryField_);
    layout->addWidget(resultsList_);

    connect(queryField_, &QLineEdit::textChanged, this, &CommandPalette::onQueryChanged);
    connect(queryField_, &QLineEdit::returnPressed, this, &CommandPalette::onActivated);
    connect(resultsList_, &QListWidget::itemActivated, this, &CommandPalette::onActivated);
}

void CommandPalette::openPalette() {
    queryField_->clear();
    refreshResults(QString());
    queryField_->setFocus();
    show();
}

void CommandPalette::refreshResults(const QString& query) {
    resultsList_->clear();
    for (const auto& match : registry_.search(query.toStdString())) {
        const QString label = QString("%1  —  %2")
                                  .arg(QString::fromStdString(match.command.title))
                                  .arg(QString::fromStdString(match.command.category));
        auto* item = new QListWidgetItem(label, resultsList_);
        item->setData(Qt::UserRole, QString::fromStdString(match.command.id));
    }
    if (resultsList_->count() > 0) {
        resultsList_->setCurrentRow(0);
    }
}

void CommandPalette::onQueryChanged(const QString& text) {
    refreshResults(text);
}

void CommandPalette::onActivated() {
    runSelected();
}

void CommandPalette::runSelected() {
    auto* item = resultsList_->currentItem();
    if (item == nullptr) {
        return;
    }
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    close();
    registry_.execute(id);
}

bool CommandPalette::eventFilter(QObject* watched, QEvent* event) {
    if (watched == queryField_ && event->type() == QEvent::KeyPress) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Down || keyEvent->key() == Qt::Key_Up) {
            const int row = resultsList_->currentRow();
            const int count = resultsList_->count();
            if (count > 0) {
                const int nextRow = keyEvent->key() == Qt::Key_Down
                                       ? std::min(row + 1, count - 1)
                                       : std::max(row - 1, 0);
                resultsList_->setCurrentRow(nextRow);
            }
            return true;
        }
        if (keyEvent->key() == Qt::Key_Escape) {
            close();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

} // namespace nexus::ui::shell
