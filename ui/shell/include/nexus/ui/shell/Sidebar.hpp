#pragma once

#include <QWidget>

#include <vector>

#include "nexus/ui/shell/NavigationCatalog.hpp"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPropertyAnimation;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Enterprise navigation sidebar: searchable, collapsible (animated width),
/// keyboard accessible via the underlying QListWidget's native navigation.
class Sidebar final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int sidebarWidth READ sidebarWidth WRITE setSidebarWidth)

public:
    explicit Sidebar(QWidget* parent = nullptr);

    void setItems(std::vector<SidebarItem> items);
    void selectItem(const QString& id);

    [[nodiscard]] bool isCollapsed() const noexcept { return collapsed_; }
    [[nodiscard]] int sidebarWidth() const;
    void setSidebarWidth(int width);

public slots:
    void toggleCollapsed();

signals:
    void itemActivated(const QString& itemId);

private slots:
    void onFilterChanged(const QString& text);
    void onItemActivated(QListWidgetItem* item);

private:
    void rebuildList(const QString& filter);

    QLineEdit* filterBox_ = nullptr;
    QListWidget* listWidget_ = nullptr;
    QPropertyAnimation* animation_ = nullptr;

    std::vector<SidebarItem> allItems_;
    bool collapsed_ = false;

    static constexpr int kExpandedWidth = 240;
    static constexpr int kCollapsedWidth = 56;
};

} // namespace nexus::ui::shell
