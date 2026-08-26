#include "nexus/ui/widgets/JsonTreeViewer.hpp"

namespace nexus::ui::widgets {

using nlohmann::json;

JsonTreeViewer::JsonTreeViewer(QWidget* parent) : QTreeWidget(parent) {
    setColumnCount(2);
    setHeaderLabels({tr("Key"), tr("Value")});
    setAlternatingRowColors(true);
}

void JsonTreeViewer::setJson(const json& document) {
    clear();
    if (!document.is_object()) {
        // Top-level scalars/arrays are rare for our use case (config
        // files are always objects) but handled anyway via a single
        // synthetic root row rather than silently showing nothing.
        populate(invisibleRootItem(), document, "(root)");
        return;
    }
    for (auto it = document.begin(); it != document.end(); ++it) {
        populate(invisibleRootItem(), it.value(), QString::fromStdString(it.key()));
    }
    expandToDepth(0);
}

void JsonTreeViewer::populate(QTreeWidgetItem* parentItem, const json& value, const QString& key) {
    auto* item = new QTreeWidgetItem(parentItem);
    item->setText(0, key);

    if (value.is_object()) {
        item->setText(1, QString("{ %1 keys }").arg(value.size()));
        for (auto it = value.begin(); it != value.end(); ++it) {
            populate(item, it.value(), QString::fromStdString(it.key()));
        }
    } else if (value.is_array()) {
        item->setText(1, QString("[ %1 items ]").arg(value.size()));
        for (std::size_t i = 0; i < value.size(); ++i) {
            populate(item, value[i], QString("[%1]").arg(i));
        }
    } else if (value.is_string()) {
        item->setText(1, QString::fromStdString(value.get<std::string>()));
    } else {
        // number, bool, or null — dump() gives a clean literal for all of these.
        item->setText(1, QString::fromStdString(value.dump()));
    }
}

} // namespace nexus::ui::widgets
