#pragma once

#include <QTreeWidget>

#include <nlohmann/json.hpp>

namespace nexus::ui::widgets {

/// Read-only tree view of a JSON document: objects and arrays expand into
/// child rows, leaves show their value with its type. Used by the
/// Configuration Viewer as an alternative to a flat text dump — better for
/// browsing structure, though the raw text is still available separately
/// for copy-paste.
class JsonTreeViewer final : public QTreeWidget {
    Q_OBJECT

public:
    explicit JsonTreeViewer(QWidget* parent = nullptr);

    /// Replaces the tree's contents with a view of `document`.
    void setJson(const nlohmann::json& document);

private:
    void populate(QTreeWidgetItem* parentItem, const nlohmann::json& value, const QString& key);
};

} // namespace nexus::ui::widgets
