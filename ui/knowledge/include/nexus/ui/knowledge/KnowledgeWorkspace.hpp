#pragma once

#include <QWidget>
#include <memory>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;
class QTextEdit;
class QListWidget;
QT_END_NAMESPACE

namespace nexus::ui::knowledge {

/// KnowledgeWorkspace handles RAG Document Indexing, Vector Memory storage,
/// semantic document search, and knowledge base document management.
class KnowledgeWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit KnowledgeWorkspace(QWidget* parent = nullptr);
    ~KnowledgeWorkspace() override = default;

private:
    void buildUi();
    void indexNewDocument();
    void performSemanticSearch(const QString& query);
    void refreshIndexedDocuments();

    QLineEdit* searchInput_ = nullptr;
    QTableWidget* docTable_ = nullptr;
    QTextEdit* searchResultsView_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace nexus::ui::knowledge
