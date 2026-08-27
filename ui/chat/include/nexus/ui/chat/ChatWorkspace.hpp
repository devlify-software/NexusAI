#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/ai/AIEngine.hpp"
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

namespace nexus::ui::chat {

/// The "AI Chat" workspace. Fully functional against an in-memory
/// ConversationStore: create/rename/delete/pin/search conversations,
/// send messages, drag-and-drop file attachments, export/import
/// conversations as JSON, and "regenerate" the last reply.
///
/// Sends go through AIEngine::generateAsync (a detached worker thread per
/// provider, since IAIProvider::generate() itself shells out to `curl`
/// via a blocking popen()). The completion callback runs on that worker
/// thread, so it's marshaled back onto the UI thread via
/// QMetaObject::invokeMethod before touching ConversationStore or any
/// widget. A generation id guards against a stale reply landing after
/// Stop was pressed or after the user switched conversations — the
/// underlying curl subprocess can't actually be killed with the current
/// provider API, so "Stop" means "ignore the result when it arrives," not
/// "cancel the in-flight request." Markdown rendering uses Qt's built-in
/// QTextBrowser Markdown support; there is no per-language syntax
/// highlighter in this slice (fenced code blocks render as monospace
/// text, which Qt's Markdown support already does on its own).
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
    void onStopGeneration();

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void refreshConversationList();
    void refreshTranscript();
    void populateProviderAndModelSelectors();
    void selectConversation(const std::string& id);
    [[nodiscard]] std::string composeFullMarkdown() const;
    /// Kicks off an async completion for `conversationId` and, on
    /// completion, either appends a new assistant message or replaces the
    /// last one (for Regenerate) — routed back to the UI thread and
    /// dropped if `requestId` no longer matches `activeGenerationId_`.
    void beginGeneration(const std::string& conversationId, const core::ai::CompletionRequest& req,
                          bool replaceLast);
    void setGeneratingState(bool generating);
    void refreshAttachmentChips();

    std::shared_ptr<core::chat::ConversationStore> store_;
    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::string currentConversationId_;
    std::vector<std::string> pendingAttachments_;
    /// Incremented on every send/regenerate/stop; a completion callback
    /// whose captured id no longer matches this is a stale or
    /// user-cancelled reply and is discarded rather than applied.
    int activeGenerationId_ = 0;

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
