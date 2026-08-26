#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/chat/ConversationStore.hpp"

QT_BEGIN_NAMESPACE
class QComboBox;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QTextBrowser;
class QLineEdit;
class QLabel;
class QPushButton;
QT_END_NAMESPACE

namespace nexus::core::ai {
class AIEngine;
}

namespace nexus::ui::chat {

/// The "AI Chat" workspace. Fully functional against an in-memory
/// ConversationStore: create/rename/delete/pin/search conversations,
/// send messages, drag-and-drop file attachments, export/import
/// conversations as JSON, and "regenerate" the last reply.
///
/// There is no AI engine behind this yet — sending a message appends a
/// clearly-labeled placeholder reply rather than pretending to be a real
/// model. Markdown rendering uses Qt's built-in QTextBrowser Markdown
/// support; there is no per-language syntax highlighter in this slice
/// (fenced code blocks render as monospace text, which Qt's Markdown
/// support already does on its own).
class ChatWorkspace final : public QWidget {
    Q_OBJECT

public:
    explicit ChatWorkspace(std::shared_ptr<core::chat::ConversationStore> store = nullptr,
                           std::shared_ptr<core::ai::AIEngine> aiEngine = nullptr,
                           QWidget* parent = nullptr);

private slots:
    void onNewConversation();
    void onConversationSelected(QListWidgetItem* item);
    void onConversationContextMenu(const QPoint& pos);
    void onSearchChanged(const QString& text);
    void onSend();
    void onRegenerate();
    void onCopyLastCodeBlock();
    void onExportConversation();
    void onImportConversation();
    void onProviderChanged(int index);
    void onModelChanged(int index);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void refreshConversationList();
    void refreshTranscript();
    void populateProviderAndModelSelectors();
    void selectConversation(const std::string& id);
    [[nodiscard]] std::string composeFullMarkdown() const;
    void appendPlaceholderReply();
    void refreshAttachmentChips();

    std::shared_ptr<core::chat::ConversationStore> store_;
    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::string currentConversationId_;
    std::vector<std::string> pendingAttachments_;

    QListWidget* conversationList_ = nullptr;
    QLineEdit* conversationSearch_ = nullptr;
    QLabel* conversationTitleLabel_ = nullptr;
    QComboBox* providerComboBox_ = nullptr;
    QComboBox* modelComboBox_ = nullptr;
    QTextBrowser* transcript_ = nullptr;
    QPlainTextEdit* composeBox_ = nullptr;
    QLabel* attachmentChipsLabel_ = nullptr;
    QPushButton* sendButton_ = nullptr;
    QPushButton* regenerateButton_ = nullptr;
    QPushButton* stopButton_ = nullptr;
};

} // namespace nexus::ui::chat
