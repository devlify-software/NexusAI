#pragma once

#include <QWidget>

#include <memory>

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::ui::widgets {
class JsonTreeViewer;
}

QT_BEGIN_NAMESPACE
class QPlainTextEdit;
class QStackedWidget;
QT_END_NAMESPACE

namespace nexus::ui::devtools {

/// Read-only view of the live configuration (via
/// ConfigurationManager::dumpPretty()). No editing here — this is
/// introspection, not a settings editor.
///
/// Two views, toggled by a button: a JsonTreeViewer (better for browsing
/// structure — collapse/expand sections) and the original raw-text dump
/// (better for copy-pasting the whole file). Both stay in sync on refresh.
class ConfigViewerWidget final : public QWidget {
    Q_OBJECT

public:
    explicit ConfigViewerWidget(std::shared_ptr<core::config::ConfigurationManager> config,
                                QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void toggleView();

private:
    std::shared_ptr<core::config::ConfigurationManager> config_;
    QStackedWidget* stack_ = nullptr;
    ui::widgets::JsonTreeViewer* treeView_ = nullptr;
    QPlainTextEdit* textEdit_ = nullptr;
};

} // namespace nexus::ui::devtools
