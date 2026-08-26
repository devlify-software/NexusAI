#include "nexus/ui/explorer/WorkspaceExplorer.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTreeView>
#include <QFileSystemModel>
#include <QTextEdit>
#include <QFrame>
#include <QFile>
#include <QDir>
#include <QHeaderView>

namespace nexus::ui::explorer {

WorkspaceExplorer::WorkspaceExplorer(QWidget* parent) : QWidget(parent) {
    buildUi();
}

void WorkspaceExplorer::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Project Workspace Explorer & File History"),
        tr("Browse source tree hierarchy, inspect codebase file structures, and view real-time file content previews."),
        this);
    mainLayout->addWidget(headerWidget);

    // Split Content: File Tree & Content Preview
    auto* contentSplit = new QHBoxLayout();
    contentSplit->setSpacing(12);

    // Left: File System Model Tree
    fileModel_ = new QFileSystemModel(this);
    fileModel_->setRootPath(QDir::currentPath());

    treeView_ = new QTreeView(this);
    treeView_->setModel(fileModel_);
    treeView_->setRootIndex(fileModel_->index(QDir::currentPath()));
    treeView_->setColumnWidth(0, 220);
    treeView_->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    connect(treeView_, &QTreeView::clicked, this, &WorkspaceExplorer::onFileSelected);

    contentSplit->addWidget(treeView_, 2);

    // Right: Preview & History Log
    auto* previewBox = new QVBoxLayout();
    previewBox->setSpacing(8);

    pathLabel_ = new QLabel(tr("Selected File: None"), this);
    pathLabel_->setStyleSheet("font-weight: 600; color: #9ca3af;");
    previewBox->addWidget(pathLabel_);

    filePreview_ = new QTextEdit(this);
    filePreview_->setReadOnly(true);
    previewBox->addWidget(filePreview_, 1);

    contentSplit->addLayout(previewBox, 3);

    mainLayout->addLayout(contentSplit, 1);
}

void WorkspaceExplorer::onFileSelected(const QModelIndex& index) {
    const QString filePath = fileModel_->filePath(index);
    pathLabel_->setText(tr("Selected File: %1").arg(filePath));

    if (fileModel_->isDir(index)) {
        filePreview_->setPlainText(tr("Directory: %1\n(Select a source file to view preview)").arg(filePath));
        return;
    }

    QFile file(filePath);
    if (file.size() > 500'000) {
        filePreview_->setPlainText(tr("File size exceeds preview threshold (> 500 KB).\nFile Path: %1").arg(filePath));
        return;
    }

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        filePreview_->setPlainText(QString::fromUtf8(file.readAll()));
    } else {
        filePreview_->setPlainText(tr("Unable to open or read file content:\n%1").arg(filePath));
    }
}

} // namespace nexus::ui::explorer
