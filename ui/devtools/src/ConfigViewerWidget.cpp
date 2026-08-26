#include "nexus/ui/devtools/ConfigViewerWidget.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/ui/widgets/JsonTreeViewer.hpp"

#include <nlohmann/json.hpp>

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace nexus::ui::devtools {

ConfigViewerWidget::ConfigViewerWidget(std::shared_ptr<core::config::ConfigurationManager> config,
                                       QWidget* parent)
    : QWidget(parent), config_(std::move(config)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* toolbar = new QHBoxLayout();
    toolbar->addWidget(new QLabel(tr("Live configuration (read-only)"), this));
    toolbar->addStretch(1);
    auto* toggleButton = new QPushButton(tr("View as Text"), this);
    auto* refreshButton = new QPushButton(tr("Refresh"), this);
    toolbar->addWidget(toggleButton);
    toolbar->addWidget(refreshButton);

    stack_ = new QStackedWidget(this);

    treeView_ = new ui::widgets::JsonTreeViewer(this);
    stack_->addWidget(treeView_);

    textEdit_ = new QPlainTextEdit(this);
    textEdit_->setReadOnly(true);
    textEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);
    textEdit_->setFont(QFont("monospace"));
    stack_->addWidget(textEdit_);

    layout->addLayout(toolbar);
    layout->addWidget(stack_, 1);

    connect(toggleButton, &QPushButton::clicked, this, [this, toggleButton]() {
        toggleView();
        toggleButton->setText(stack_->currentWidget() == treeView_ ? tr("View as Text")
                                                                   : tr("View as Tree"));
    });
    connect(refreshButton, &QPushButton::clicked, this, &ConfigViewerWidget::refresh);
    refresh();
}

void ConfigViewerWidget::toggleView() {
    stack_->setCurrentWidget(stack_->currentWidget() == treeView_
                                ? static_cast<QWidget*>(textEdit_)
                                : static_cast<QWidget*>(treeView_));
}

void ConfigViewerWidget::refresh() {
    const auto raw = config_->dumpPretty();
    textEdit_->setPlainText(QString::fromStdString(raw));
    treeView_->setJson(nlohmann::json::parse(raw));
}

} // namespace nexus::ui::devtools
