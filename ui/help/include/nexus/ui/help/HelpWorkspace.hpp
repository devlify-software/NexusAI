#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
class QTextBrowser;
class QTreeWidget;
class QLineEdit;
QT_END_NAMESPACE

namespace nexus::ui::help {

/// HelpWorkspace provides interactive user documentation, keyboard shortcut cheat sheet, API reference guides, and system diagnostics information.
class HelpWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit HelpWorkspace(QWidget* parent = nullptr);
    ~HelpWorkspace() override = default;

private:
    void buildUi();
    void filterHelpTopics(const QString& query);

    QLineEdit* searchEdit_ = nullptr;
    QTreeWidget* topicsTree_ = nullptr;
    QTextBrowser* docViewer_ = nullptr;
};

} // namespace nexus::ui::help
