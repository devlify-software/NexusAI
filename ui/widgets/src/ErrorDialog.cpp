#include "nexus/ui/widgets/ErrorDialog.hpp"

#include <QApplication>
#include <QClipboard>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace nexus::ui::widgets {

ErrorDialog::ErrorDialog(const QString& title, const QString& friendlyMessage,
                         const QString& technicalDetails, QWidget* parent)
    : QDialog(parent), friendlyMessage_(friendlyMessage), technicalDetails_(technicalDetails),
      title_(title) {
    setWindowTitle(title);
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);

    auto* messageLabel = new QLabel(friendlyMessage_, this);
    messageLabel->setWordWrap(true);
    messageLabel->setStyleSheet("font-size: 13px;");
    layout->addWidget(messageLabel);

    detailsView_ = new QPlainTextEdit(this);
    detailsView_->setReadOnly(true);
    detailsView_->setPlainText(technicalDetails_);
    detailsView_->setFont(QFont("monospace"));
    detailsView_->setVisible(false);
    detailsView_->setMaximumHeight(160);
    layout->addWidget(detailsView_);

    auto* buttonRow = new QHBoxLayout();
    detailsToggle_ = new QPushButton(tr("Show Details"), this);
    detailsToggle_->setVisible(!technicalDetails_.isEmpty());
    auto* copyButton = new QPushButton(tr("Copy Error"), this);
    auto* closeButton = new QPushButton(tr("Close"), this);
    closeButton->setDefault(true);

    buttonRow->addWidget(detailsToggle_);
    buttonRow->addWidget(copyButton);
    buttonRow->addStretch(1);
    buttonRow->addWidget(closeButton);

    layout->addLayout(buttonRow);

    connect(detailsToggle_, &QPushButton::clicked, this, &ErrorDialog::onToggleDetails);
    connect(copyButton, &QPushButton::clicked, this, &ErrorDialog::onCopyError);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

void ErrorDialog::setSuggestion(const QString& suggestion) {
    if (suggestion.isEmpty()) {
        return;
    }
    auto* suggestionLabel = new QLabel(tr("Suggestion: %1").arg(suggestion), this);
    suggestionLabel->setWordWrap(true);
    suggestionLabel->setStyleSheet("color: palette(mid); font-size: 12px;");
    // Insert right after the message label (index 0), before the details view.
    qobject_cast<QVBoxLayout*>(layout())->insertWidget(1, suggestionLabel);
}

void ErrorDialog::setRetryCallback(std::function<void()> callback) {
    retryCallback_ = std::move(callback);
    if (retryButton_ == nullptr) {
        retryButton_ = new QPushButton(tr("Retry"), this);
        // Insert before the stretch in the button row (last layout item).
        auto* buttonRow = qobject_cast<QHBoxLayout*>(layout()->itemAt(layout()->count() - 1)->layout());
        buttonRow->insertWidget(2, retryButton_);
        connect(retryButton_, &QPushButton::clicked, this, &ErrorDialog::onRetry);
    }
}

void ErrorDialog::onToggleDetails() {
    const bool nowVisible = !detailsView_->isVisible();
    detailsView_->setVisible(nowVisible);
    detailsToggle_->setText(nowVisible ? tr("Hide Details") : tr("Show Details"));
    adjustSize();
}

void ErrorDialog::onCopyError() {
    QString combined = title_ + "\n\n" + friendlyMessage_;
    if (!technicalDetails_.isEmpty()) {
        combined += "\n\n" + technicalDetails_;
    }
    QApplication::clipboard()->setText(combined);
}

void ErrorDialog::onRetry() {
    emit retryRequested();
    if (retryCallback_) {
        retryCallback_();
    }
    accept();
}

void ErrorDialog::showError(QWidget* parent, const QString& title, const QString& friendlyMessage,
                           const QString& technicalDetails, const QString& suggestion,
                           std::function<void()> retryCallback) {
    ErrorDialog dialog(title, friendlyMessage, technicalDetails, parent);
    dialog.setSuggestion(suggestion);
    if (retryCallback) {
        dialog.setRetryCallback(std::move(retryCallback));
    }
    dialog.exec();
}

} // namespace nexus::ui::widgets
