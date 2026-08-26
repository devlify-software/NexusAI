#include "nexus/ui/devtools/DebugConsoleWidget.hpp"

#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace nexus::ui::devtools {

DebugConsoleWidget::DebugConsoleWidget(std::shared_ptr<core::commands::CommandRegistry> commands,
                                       QWidget* parent)
    : QWidget(parent), commands_(std::move(commands)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    layout->addWidget(new QLabel(
        tr("Search and run any registered application command."), this));

    queryField_ = new QLineEdit(this);
    queryField_->setPlaceholderText(tr("Search commands…"));
    layout->addWidget(queryField_);

    resultsList_ = new QListWidget(this);
    resultsList_->setMaximumHeight(140);
    layout->addWidget(resultsList_);

    auto* runButton = new QPushButton(tr("Run Selected"), this);
    layout->addWidget(runButton);

    outputLog_ = new QPlainTextEdit(this);
    outputLog_->setReadOnly(true);
    outputLog_->setFont(QFont("monospace"));
    layout->addWidget(outputLog_, 1);

    connect(queryField_, &QLineEdit::textChanged, this, &DebugConsoleWidget::onQueryChanged);
    connect(runButton, &QPushButton::clicked, this, &DebugConsoleWidget::onRunSelected);
    connect(resultsList_, &QListWidget::itemActivated, this, &DebugConsoleWidget::onRunSelected);

    onQueryChanged(QString());
}

void DebugConsoleWidget::onQueryChanged(const QString& text) {
    resultsList_->clear();
    for (const auto& match : commands_->search(text.toStdString())) {
        auto* item = new QListWidgetItem(
            QString("%1  —  %2")
                .arg(QString::fromStdString(match.command.title))
                .arg(QString::fromStdString(match.command.category)),
            resultsList_);
        item->setData(Qt::UserRole, QString::fromStdString(match.command.id));
    }
    if (resultsList_->count() > 0) {
        resultsList_->setCurrentRow(0);
    }
}

void DebugConsoleWidget::onRunSelected() {
    auto* item = resultsList_->currentItem();
    if (item == nullptr) {
        return;
    }
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");

    try {
        commands_->execute(id);
        log(QString("[%1] Ran '%2' — OK").arg(timestamp, QString::fromStdString(id)));
    } catch (const std::exception& ex) {
        log(QString("[%1] Ran '%2' — threw: %3")
               .arg(timestamp, QString::fromStdString(id), QString::fromStdString(ex.what())));
    }
}

void DebugConsoleWidget::log(const QString& line) {
    outputLog_->appendPlainText(line);
}

} // namespace nexus::ui::devtools
