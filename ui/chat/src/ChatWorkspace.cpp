#include "nexus/ui/chat/ChatWorkspace.hpp"

#include <QProcess>

#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/chat/ConversationStore.hpp"
#include "nexus/core/chat/MarkdownUtils.hpp"
#include "nexus/ui/widgets/ErrorDialog.hpp"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStringList>
#include <QTextBrowser>
#include <QTextCursor>
#include <QVBoxLayout>

#include <fstream>
#include <sstream>

namespace nexus::ui::chat {

using core::chat::Conversation;

namespace {
constexpr int kConversationIdRole = Qt::UserRole;
}

ChatWorkspace::ChatWorkspace(std::shared_ptr<core::chat::ConversationStore> store,
                           std::shared_ptr<core::ai::AIEngine> aiEngine,
                           QWidget* parent)
    : QWidget(parent),
      store_(store ? std::move(store) : std::make_shared<core::chat::ConversationStore>()),
      aiEngine_(aiEngine ? std::move(aiEngine) : std::make_shared<core::ai::AIEngine>()) {
    setAcceptDrops(true);

    auto* splitter = new QSplitter(this);

    // --- Left: conversation list ---
    auto* leftPane = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(8, 8, 8, 8);

    conversationSearch_ = new QLineEdit(leftPane);
    conversationSearch_->setPlaceholderText(tr("Search conversations…"));

    auto* btnLayout = new QHBoxLayout();
    auto* newButton = new QPushButton(tr("New Conversation"), leftPane);
    newButton->setObjectName("primaryBtn");

    auto* clearAllBtn = new QPushButton(tr("Clear All"), leftPane);
    clearAllBtn->setToolTip(tr("Delete all conversations"));
    connect(clearAllBtn, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, tr("Clear All Conversations"),
                                  tr("Are you sure you want to delete all conversations?"),
                                  QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
            for (const auto& conv : store_->listConversations()) {
                store_->deleteConversation(conv.id);
            }
            currentConversationId_.clear();
            refreshConversationList();
            conversationTitleLabel_->setText(tr("No conversation selected"));
            transcript_->clear();
        }
    });

    btnLayout->addWidget(newButton, 2);
    btnLayout->addWidget(clearAllBtn, 1);

    conversationList_ = new QListWidget(leftPane);
    conversationList_->setContextMenuPolicy(Qt::CustomContextMenu);

    leftLayout->addWidget(conversationSearch_);
    leftLayout->addLayout(btnLayout);
    leftLayout->addWidget(conversationList_, 1);

    // --- Right: transcript + compose ---
    auto* rightPane = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(8, 8, 8, 8);

    auto* toolbar = new QHBoxLayout();
    conversationTitleLabel_ = new QLabel(tr("No conversation selected"), rightPane);
    conversationTitleLabel_->setStyleSheet("font-weight: 600; font-size: 15px;");
    
    providerComboBox_ = new QComboBox(rightPane);
    modelComboBox_ = new QComboBox(rightPane);
    providerComboBox_->setToolTip(tr("Select AI Provider (Ollama / OpenAI / MockAI)"));
    modelComboBox_->setToolTip(tr("Select Model"));

    auto* jarvisModeBtn = new QPushButton(tr("J.A.R.V.I.S. Mode"), rightPane);
    jarvisModeBtn->setToolTip(tr("Activate JARVIS AI Interactive Personality"));
    jarvisModeBtn->setStyleSheet("QPushButton { background-color: rgba(0, 240, 255, 0.15); color: #00F0FF; border: 1px solid #00F0FF; font-weight: 700; border-radius: 4px; padding: 4px 10px; }"
                                 "QPushButton:hover { background-color: #00F0FF; color: #040914; }");
    connect(jarvisModeBtn, &QPushButton::clicked, this, [this]() {
        auto conversation = store_->createConversation("J.A.R.V.I.S. Interactive AI");
        store_->addMessage(conversation.id, "assistant",
                           "Good day, sir. Systems operational. All core AI modules, security policies, and automation workflows are online and ready for your command.");
        refreshConversationList();
        selectConversation(conversation.id);
        QProcess::startDetached("spd-say", QStringList{"Good day, sir. Systems operational. All core AI modules are online and ready for your command."});
    });

    regenerateButton_ = new QPushButton(tr("Regenerate"), rightPane);
    stopButton_ = new QPushButton(tr("Stop"), rightPane);
    stopButton_->setEnabled(false);
    stopButton_->setToolTip(
        tr("Nothing to stop — no active background model generation running."));
    auto* copyCodeButton = new QPushButton(tr("Copy Last Code Block"), rightPane);
    auto* exportButton = new QPushButton(tr("Export…"), rightPane);
    auto* importButton = new QPushButton(tr("Import…"), rightPane);

    toolbar->addWidget(conversationTitleLabel_);
    toolbar->addStretch(1);
    toolbar->addWidget(jarvisModeBtn);
    toolbar->addWidget(providerComboBox_);
    toolbar->addWidget(modelComboBox_);
    toolbar->addWidget(regenerateButton_);
    toolbar->addWidget(stopButton_);
    toolbar->addWidget(copyCodeButton);
    toolbar->addWidget(exportButton);
    toolbar->addWidget(importButton);

    transcript_ = new QTextBrowser(rightPane);
    transcript_->setOpenExternalLinks(false);

    attachmentChipsLabel_ = new QLabel(rightPane);
    attachmentChipsLabel_->setWordWrap(true);
    attachmentChipsLabel_->setVisible(false);
    attachmentChipsLabel_->setStyleSheet("color: #3B82F6; background-color: #131622; border: 1px solid #262B3D; border-radius: 6px; padding: 4px 8px; font-weight: 500;");

    composeBox_ = new QPlainTextEdit(rightPane);
    composeBox_->setPlaceholderText(
        tr("Type a message or prompt… (drag & drop files to attach them)"));
    composeBox_->setFixedHeight(90);

    sendButton_ = new QPushButton(tr("Send"), rightPane);
    sendButton_->setObjectName("primaryBtn");

    auto* composeRow = new QHBoxLayout();
    composeRow->addWidget(composeBox_, 1);
    composeRow->addWidget(sendButton_);

    rightLayout->addLayout(toolbar);
    rightLayout->addWidget(transcript_, 1);
    rightLayout->addWidget(attachmentChipsLabel_);
    rightLayout->addLayout(composeRow);

    splitter->addWidget(leftPane);
    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({260, 640});

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->addWidget(splitter);

    connect(newButton, &QPushButton::clicked, this, &ChatWorkspace::onNewConversation);
    connect(conversationList_, &QListWidget::itemClicked, this,
           &ChatWorkspace::onConversationSelected);
    connect(conversationList_, &QListWidget::customContextMenuRequested, this,
           &ChatWorkspace::onConversationContextMenu);
    connect(conversationSearch_, &QLineEdit::textChanged, this, &ChatWorkspace::onSearchChanged);
    connect(sendButton_, &QPushButton::clicked, this, &ChatWorkspace::onSend);
    connect(regenerateButton_, &QPushButton::clicked, this, &ChatWorkspace::onRegenerate);
    connect(stopButton_, &QPushButton::clicked, this, &ChatWorkspace::onStopGeneration);
    connect(copyCodeButton, &QPushButton::clicked, this, &ChatWorkspace::onCopyLastCodeBlock);
    connect(exportButton, &QPushButton::clicked, this, &ChatWorkspace::onExportConversation);
    connect(importButton, &QPushButton::clicked, this, &ChatWorkspace::onImportConversation);
    connect(providerComboBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ChatWorkspace::onProviderChanged);
    connect(modelComboBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ChatWorkspace::onModelChanged);

    populateProviderAndModelSelectors();

    // Start with one conversation if store is empty
    auto existing = store_->listConversations();
    if (existing.empty()) {
        auto first = store_->createConversation(tr("New Conversation").toStdString());
        refreshConversationList();
        selectConversation(first.id);
    } else {
        refreshConversationList();
        selectConversation(existing.front().id);
    }
}

void ChatWorkspace::onNewConversation() {
    bool ok = false;
    const QString title = QInputDialog::getText(this, tr("New Conversation"), tr("Title:"),
                                                QLineEdit::Normal, tr("New Conversation"), &ok);
    if (!ok || title.trimmed().isEmpty()) {
        return;
    }
    auto conversation = store_->createConversation(title.toStdString());
    refreshConversationList();
    selectConversation(conversation.id);
}

void ChatWorkspace::onConversationSelected(QListWidgetItem* item) {
    if (item == nullptr) {
        return;
    }
    selectConversation(item->data(kConversationIdRole).toString().toStdString());
}

void ChatWorkspace::onConversationContextMenu(const QPoint& pos) {
    auto* item = conversationList_->itemAt(pos);
    if (item == nullptr) {
        return;
    }
    const auto id = item->data(kConversationIdRole).toString().toStdString();
    auto conversation = store_->findConversation(id);
    if (!conversation.has_value()) {
        return;
    }

    QMenu menu(this);
    auto* renameAction = menu.addAction(tr("Rename…"));
    auto* pinAction = menu.addAction(conversation->pinned ? tr("Unpin") : tr("Pin"));
    auto* deleteAction = menu.addAction(tr("Delete"));

    auto* chosen = menu.exec(conversationList_->mapToGlobal(pos));
    if (chosen == renameAction) {
        bool ok = false;
        const QString newTitle = QInputDialog::getText(
            this, tr("Rename Conversation"), tr("Title:"), QLineEdit::Normal,
            QString::fromStdString(conversation->title), &ok);
        if (ok && !newTitle.trimmed().isEmpty()) {
            store_->renameConversation(id, newTitle.toStdString());
        }
    } else if (chosen == pinAction) {
        store_->setPinned(id, !conversation->pinned);
    } else if (chosen == deleteAction) {
        if (id == currentConversationId_ && stopButton_->isEnabled()) {
            // A generation is in flight for this conversation (stop is
            // enabled while generating) — deleting is still safe (the
            // completion callback now catches ConversationNotFoundError),
            // but bump the generation id too so we don't briefly show a
            // "generating…" state for a conversation that no longer exists.
            ++activeGenerationId_;
            setGeneratingState(false);
        }
        store_->deleteConversation(id);
        if (id == currentConversationId_) {
            currentConversationId_.clear();
        }
    }

    refreshConversationList();
    if (currentConversationId_.empty()) {
        auto remaining = store_->listConversations();
        if (!remaining.empty()) {
            selectConversation(remaining.front().id);
        } else {
            conversationTitleLabel_->setText(tr("No conversation selected"));
            transcript_->clear();
        }
    } else {
        refreshTranscript();
    }
}

void ChatWorkspace::onSearchChanged(const QString& text) {
    conversationList_->clear();
    for (const auto& conversation : store_->search(text.toStdString())) {
        auto* item =
            new QListWidgetItem(QString::fromStdString(conversation.title), conversationList_);
        item->setData(kConversationIdRole, QString::fromStdString(conversation.id));
        if (conversation.pinned) {
            item->setText("[Pinned] " + item->text());
        }
        if (conversation.id == currentConversationId_) {
            conversationList_->setCurrentItem(item);
        }
    }
}

void ChatWorkspace::refreshConversationList() {
    onSearchChanged(conversationSearch_->text());
}

void ChatWorkspace::selectConversation(const std::string& id) {
    currentConversationId_ = id;
    auto conversation = store_->findConversation(id);
    if (conversation.has_value()) {
        conversationTitleLabel_->setText(QString::fromStdString(conversation->title));
    }
    for (int row = 0; row < conversationList_->count(); ++row) {
        auto* item = conversationList_->item(row);
        if (item->data(kConversationIdRole).toString().toStdString() == id) {
            conversationList_->setCurrentItem(item);
            break;
        }
    }
    refreshTranscript();
}

std::string ChatWorkspace::composeFullMarkdown() const {
    if (currentConversationId_.empty()) {
        return {};
    }
    std::ostringstream out;
    for (const auto& message : store_->messages(currentConversationId_)) {
        const bool isUser = (message.role == "user");
        const std::string speaker = isUser ? "You" : "NexusAI Assistant";
        const std::string bg = isUser ? "rgba(0, 240, 255, 0.08)" : "#071325";
        const std::string border = isUser ? "rgba(0, 240, 255, 0.35)" : "#1B3B60";
        const std::string badgeBg = isUser ? "rgba(0, 240, 255, 0.2)" : "rgba(16, 185, 129, 0.2)";
        const std::string badgeColor = isUser ? "#00F0FF" : "#10B981";

        out << "<div style='margin-bottom: 16px; padding: 14px 18px; background-color: " << bg
            << "; border: 1px solid " << border << "; border-radius: 12px; font-family: Inter, Segoe UI, sans-serif;'>"
            << "<div style='margin-bottom: 8px; font-weight: 600; font-size: 13px; color: #E0F7FC;'>"
            << "<span style='background-color: " << badgeBg << "; color: " << badgeColor << "; border: 1px solid " << border << "; padding: 2px 8px; border-radius: 10px; font-size: 11px; font-weight: 700; margin-right: 8px;'>"
            << (isUser ? "USER" : "ASSISTANT") << "</span> "
            << speaker << "</div>"
            << "<div style='font-size: 13px; color: #E0F7FC; line-height: 1.6;'>" << message.content << "</div>";

        if (!message.attachmentPaths.empty()) {
            out << "<div style='margin-top: 8px; font-size: 11px; color: #7DD3FC;'>";
            for (const auto& attachment : message.attachmentPaths) {
                out << "<code style='background-color: #0E1E36; padding: 2px 6px; border-radius: 4px; color: #00F0FF; font-family: Consolas, monospace;'>" << attachment << "</code> ";
            }
            out << "</div>";
        }
        out << "</div>";
    }
    return out.str();
}

void ChatWorkspace::refreshTranscript() {
    transcript_->setHtml(QString::fromStdString(composeFullMarkdown()));
    transcript_->moveCursor(QTextCursor::End);
}

void ChatWorkspace::onSend() {
    if (currentConversationId_.empty()) {
        return;
    }
    const QString text = composeBox_->toPlainText().trimmed();
    if (text.isEmpty() && pendingAttachments_.empty()) {
        return;
    }

    store_->addMessage(currentConversationId_, "user", text.toStdString(), pendingAttachments_);
    pendingAttachments_.clear();
    refreshAttachmentChips();
    composeBox_->clear();
    refreshConversationList();
    refreshTranscript();

    core::ai::CompletionRequest req;
    if (conversationTitleLabel_->text().contains("J.A.R.V.I.S", Qt::CaseInsensitive)) {
        req.prompt = "System Instruction: You are J.A.R.V.I.S., the advanced, polite, highly capable AI desktop assistant. Address the user respectfully as 'sir' or 'ma'am' and respond with expert intelligence:\n\n" + text.toStdString();
    } else {
        req.prompt = text.toStdString();
    }
    if (modelComboBox_ && modelComboBox_->count() > 0) {
        req.model = modelComboBox_->currentText().toStdString();
    }
    beginGeneration(currentConversationId_, req, /*replaceLast=*/false);
}

void ChatWorkspace::populateProviderAndModelSelectors() {
    if (!aiEngine_ || !providerComboBox_ || !modelComboBox_) return;

    providerComboBox_->blockSignals(true);
    modelComboBox_->blockSignals(true);

    providerComboBox_->clear();
    for (const auto& name : aiEngine_->registeredProviders()) {
        providerComboBox_->addItem(QString::fromStdString(name));
    }

    auto active = aiEngine_->activeProvider();
    if (active) {
        int idx = providerComboBox_->findText(QString::fromStdString(active->providerName()));
        if (idx >= 0) providerComboBox_->setCurrentIndex(idx);

        modelComboBox_->clear();
        for (const auto& model : active->availableModels()) {
            modelComboBox_->addItem(QString::fromStdString(model));
        }
    }

    providerComboBox_->blockSignals(false);
    modelComboBox_->blockSignals(false);
}

void ChatWorkspace::onProviderChanged(int index) {
    if (!aiEngine_ || index < 0) return;
    const std::string name = providerComboBox_->itemText(index).toStdString();
    aiEngine_->setActiveProvider(name);

    modelComboBox_->blockSignals(true);
    modelComboBox_->clear();
    auto active = aiEngine_->activeProvider();
    if (active) {
        for (const auto& model : active->availableModels()) {
            modelComboBox_->addItem(QString::fromStdString(model));
        }
    }
    modelComboBox_->blockSignals(false);
}

void ChatWorkspace::onModelChanged(int index) {
    (void)index;
}

void ChatWorkspace::setGeneratingState(bool generating) {
    sendButton_->setEnabled(!generating);
    regenerateButton_->setEnabled(!generating);
    stopButton_->setEnabled(generating);
    stopButton_->setToolTip(generating
        ? tr("Stop waiting for this reply. The request already sent to the "
             "provider can't be cancelled mid-flight — this just discards "
             "the result when it arrives.")
        : tr("Nothing to stop — no active background model generation running."));
}

void ChatWorkspace::beginGeneration(const std::string& conversationId,
                                     const core::ai::CompletionRequest& req, bool replaceLast) {
    if (!aiEngine_) return;

    const int requestId = ++activeGenerationId_;
    setGeneratingState(true);

    aiEngine_->generateAsync(req, [this, conversationId, requestId, replaceLast](
                                       const std::string& chunk, bool isFinished) {
        if (!isFinished) return; // this provider's callback only fires once, at completion
        // generateAsync's callback runs on a detached worker thread (see
        // GeminiProvider::generateAsync et al.) — never touch Qt widgets
        // or ConversationStore from here directly.
        QMetaObject::invokeMethod(this, [this, conversationId, requestId, replaceLast, chunk]() {
            if (requestId != activeGenerationId_) {
                return; // Stop was pressed, or another send/regenerate superseded this one
            }
            setGeneratingState(false);
            try {
                if (replaceLast) {
                    store_->replaceLastMessage(conversationId, "assistant", chunk);
                } else {
                    store_->addMessage(conversationId, "assistant", chunk);
                }
            } catch (const core::chat::ConversationNotFoundError&) {
                // The conversation was deleted while this reply was in
                // flight — nothing to attach the reply to. Drop it rather
                // than let the exception escape into the Qt event loop.
                return;
            }
            if (conversationId == currentConversationId_) {
                refreshConversationList();
                refreshTranscript();
            }
        }, Qt::QueuedConnection);
    });
}

void ChatWorkspace::onRegenerate() {
    if (currentConversationId_.empty()) {
        return;
    }
    auto messages = store_->messages(currentConversationId_);
    if (messages.empty() || messages.back().role != "assistant") {
        return; // nothing to regenerate
    }

    std::string lastPrompt;
    if (messages.size() >= 2) {
        lastPrompt = messages[messages.size() - 2].content;
    }

    core::ai::CompletionRequest req;
    req.prompt = lastPrompt;
    if (modelComboBox_ && modelComboBox_->count() > 0) {
        req.model = modelComboBox_->currentText().toStdString();
    }
    beginGeneration(currentConversationId_, req, /*replaceLast=*/true);
}

void ChatWorkspace::onStopGeneration() {
    // No true cancellation available (see beginGeneration's comment) — bump
    // the generation id so the in-flight callback's id check fails and its
    // result is discarded when it eventually arrives.
    ++activeGenerationId_;
    setGeneratingState(false);
}

void ChatWorkspace::onCopyLastCodeBlock() {
    const auto markdown = composeFullMarkdown();
    auto codeBlock = core::chat::extractLastCodeBlock(markdown);
    if (!codeBlock.has_value()) {
        QMessageBox::information(this, tr("Copy Last Code Block"),
                                 tr("No fenced code block found in this conversation."));
        return;
    }
    QApplication::clipboard()->setText(QString::fromStdString(*codeBlock));
}

void ChatWorkspace::onExportConversation() {
    if (currentConversationId_.empty()) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("Export Conversation"),
                                                       "conversation.json", "JSON (*.json)");
    if (path.isEmpty()) {
        return;
    }
    const auto json = store_->exportConversationToJson(currentConversationId_);
    std::ofstream out(path.toStdString());
    if (!out.is_open()) {
        ui::widgets::ErrorDialog::showError(
            this, tr("Export Failed"), tr("Could not write the conversation to the chosen file."),
            tr("Target path: %1").arg(path),
            tr("Check that the folder is writable and there's free disk space, then try again."),
            [this]() { onExportConversation(); });
        return;
    }
    out << json;
}

void ChatWorkspace::onImportConversation() {
    const QString path =
        QFileDialog::getOpenFileName(this, tr("Import Conversation"), QString(), "JSON (*.json)");
    if (path.isEmpty()) {
        return;
    }
    std::ifstream in(path.toStdString());
    if (!in.is_open()) {
        ui::widgets::ErrorDialog::showError(
            this, tr("Import Failed"), tr("Could not read the chosen file."),
            tr("Source path: %1").arg(path),
            tr("Check that the file still exists and you have permission to read it."),
            [this]() { onImportConversation(); });
        return;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();

    try {
        auto imported = store_->importConversationFromJson(buffer.str());
        refreshConversationList();
        selectConversation(imported.id);
    } catch (const std::exception& ex) {
        ui::widgets::ErrorDialog::showError(
            this, tr("Import Failed"),
            tr("The file doesn't look like a valid exported conversation."),
            QString::fromStdString(ex.what()),
            tr("Make sure this file was produced by NexusAI's \"Export…\" and hasn't been "
               "edited."),
            [this]() { onImportConversation(); });
    }
}

void ChatWorkspace::refreshAttachmentChips() {
    if (pendingAttachments_.empty()) {
        attachmentChipsLabel_->setVisible(false);
        return;
    }
    QStringList names;
    for (const auto& path : pendingAttachments_) {
        names << QFileInfo(QString::fromStdString(path)).fileName();
    }
    attachmentChipsLabel_->setText(tr("Attached: ") + names.join(", "));
    attachmentChipsLabel_->setVisible(true);
}

void ChatWorkspace::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void ChatWorkspace::dropEvent(QDropEvent* event) {
    if (!event->mimeData()->hasUrls()) {
        return;
    }
    for (const auto& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            pendingAttachments_.push_back(url.toLocalFile().toStdString());
        }
    }
    refreshAttachmentChips();
    event->acceptProposedAction();
}

} // namespace nexus::ui::chat
