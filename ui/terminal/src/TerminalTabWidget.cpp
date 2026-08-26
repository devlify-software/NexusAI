#include "nexus/ui/terminal/TerminalTabWidget.hpp"

#include "nexus/ui/widgets/AnimationUtils.hpp"
#include "nexus/ui/widgets/LoadingOverlay.hpp"

#include <QFont>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextCursor>
#include <QVBoxLayout>

#include <algorithm>

namespace nexus::ui::terminal {

using core::terminal::TerminalSession;

TerminalTabWidget::TerminalTabWidget(QString workingDirectory, QWidget* parent)
    : QWidget(parent), session_(std::move(workingDirectory)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    output_ = new QPlainTextEdit(this);
    output_->setReadOnly(true);
    output_->setLineWrapMode(QPlainTextEdit::NoWrap);
    output_->setFont(QFont("monospace"));

    input_ = new QLineEdit(this);
    input_->setFont(QFont("monospace"));
    input_->setPlaceholderText(tr("Type a command and press Enter…"));
    input_->installEventFilter(this);

    layout->addWidget(output_, 1);
    layout->addWidget(input_);

    input_->setEnabled(false); // re-enabled once the shell actually starts

    loadingOverlay_ = new ui::widgets::LoadingOverlay(tr("Starting shell…"), this);
    loadingOverlay_->setGeometry(rect());
    loadingOverlay_->show();
    loadingOverlay_->raise();

    connect(&session_, &TerminalSession::outputReceived, this, &TerminalTabWidget::onOutput);
    connect(&session_, &TerminalSession::errorReceived, this, &TerminalTabWidget::onError);
    connect(&session_, &TerminalSession::finished, this, &TerminalTabWidget::onFinished);
    connect(&session_, &TerminalSession::started, this, &TerminalTabWidget::onSessionStarted);
    connect(input_, &QLineEdit::returnPressed, this, &TerminalTabWidget::onReturnPressed);

    session_.start();
}

void TerminalTabWidget::onSessionStarted() {
    input_->setEnabled(true);
    appendText(tr("[session started in %1]\n").arg(session_.workingDirectory()), false);

    if (loadingOverlay_ != nullptr) {
        auto* overlay = loadingOverlay_;
        loadingOverlay_ = nullptr;
        ui::widgets::animation::fadeOut(overlay, 200, [overlay]() { overlay->deleteLater(); });
    }
}

void TerminalTabWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (loadingOverlay_ != nullptr) {
        loadingOverlay_->setGeometry(rect());
    }
}

void TerminalTabWidget::onReturnPressed() {
    const QString text = input_->text();
    input_->clear();
    historyBrowseIndex_ = -1;

    appendText("$ " + text + "\n", false);
    session_.sendInput(text);
}

void TerminalTabWidget::onOutput(const QString& text) {
    appendText(text, false);
}

void TerminalTabWidget::onError(const QString& text) {
    appendText(text, true);
}

void TerminalTabWidget::onFinished(int exitCode) {
    appendText(tr("\n[shell exited with code %1]\n").arg(exitCode), true);
    input_->setEnabled(false);
}

void TerminalTabWidget::appendText(const QString& text, bool /*isError*/) {
    const bool wasAtBottom =
        output_->verticalScrollBar()->value() == output_->verticalScrollBar()->maximum();
    output_->moveCursor(QTextCursor::End);
    output_->insertPlainText(text);
    if (wasAtBottom) {
        output_->verticalScrollBar()->setValue(output_->verticalScrollBar()->maximum());
    }
}

void TerminalTabWidget::navigateHistory(int direction) {
    const auto history = session_.commandHistory();
    if (history.empty()) {
        return;
    }

    if (historyBrowseIndex_ == -1) {
        historyBrowseIndex_ = static_cast<int>(history.size());
    }
    historyBrowseIndex_ += direction;
    historyBrowseIndex_ = std::clamp(historyBrowseIndex_, 0, static_cast<int>(history.size()));

    if (historyBrowseIndex_ == static_cast<int>(history.size())) {
        input_->clear();
    } else {
        input_->setText(history[static_cast<std::size_t>(historyBrowseIndex_)]);
    }
}

bool TerminalTabWidget::eventFilter(QObject* watched, QEvent* event) {
    if (watched == input_ && event->type() == QEvent::KeyPress) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);

        if (keyEvent->key() == Qt::Key_Up) {
            navigateHistory(-1);
            return true;
        }
        if (keyEvent->key() == Qt::Key_Down) {
            navigateHistory(1);
            return true;
        }
        if (keyEvent->key() == Qt::Key_C && keyEvent->modifiers().testFlag(Qt::ControlModifier)) {
            session_.interrupt();
            appendText(tr("^C\n"), false);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace nexus::ui::terminal
