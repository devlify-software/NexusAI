#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
class QTreeView;
class QFileSystemModel;
class QTextEdit;
class QLineEdit;
class QLabel;
QT_END_NAMESPACE

namespace nexus::ui::explorer {

/// WorkspaceExplorer provides real workspace file tree navigation, history log auditing, and file contents preview.
class WorkspaceExplorer : public QWidget {
    Q_OBJECT

public:
    explicit WorkspaceExplorer(QWidget* parent = nullptr);
    ~WorkspaceExplorer() override = default;

private:
    void buildUi();
    void onFileSelected(const QModelIndex& index);

    QFileSystemModel* fileModel_ = nullptr;
    QTreeView* treeView_ = nullptr;
    QTextEdit* filePreview_ = nullptr;
    QLabel* pathLabel_ = nullptr;
};

} // namespace nexus::ui::explorer
