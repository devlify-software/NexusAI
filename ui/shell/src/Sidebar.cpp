#include "nexus/ui/shell/Sidebar.hpp"

#include <QLineEdit>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QSize>
#include <QStyle>
#include <QVBoxLayout>

namespace nexus::ui::shell {

Sidebar::Sidebar(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->setSpacing(4);

    filterBox_ = new QLineEdit(this);
    filterBox_->setPlaceholderText("Search navigation…");
    filterBox_->setClearButtonEnabled(true);
    filterBox_->setContentsMargins(8, 0, 8, 0);
    filterBox_->setAccessibleName("Search navigation");

    listWidget_ = new QListWidget(this);
    listWidget_->setObjectName("sidebar");
    listWidget_->setFrameShape(QFrame::NoFrame);
    listWidget_->setFocusPolicy(Qt::StrongFocus);
    listWidget_->setAccessibleName("Navigation");
    listWidget_->setAccessibleDescription("List of application sections");
    listWidget_->setIconSize(QSize(18, 18));

    layout->addWidget(filterBox_);
    layout->addWidget(listWidget_, 1);

    connect(filterBox_, &QLineEdit::textChanged, this, &Sidebar::onFilterChanged);
    connect(listWidget_, &QListWidget::itemActivated, this, &Sidebar::onItemActivated);
    connect(listWidget_, &QListWidget::itemClicked, this, &Sidebar::onItemActivated);

    animation_ = new QPropertyAnimation(this, "sidebarWidth", this);
    animation_->setDuration(180);

    setSidebarWidth(kExpandedWidth);
}

void Sidebar::setItems(std::vector<SidebarItem> items) {
    allItems_ = std::move(items);
    rebuildList(filterBox_->text());
}

void Sidebar::rebuildList(const QString& filter) {
    listWidget_->clear();
    const QString needle = filter.trimmed().toLower();

    for (const auto& item : allItems_) {
        const QString label = QString::fromStdString(item.label);
        if (!needle.isEmpty() && !label.toLower().contains(needle)) {
            continue;
        }
        const QIcon icon = style()->standardIcon(item.icon);
        auto* listItem = new QListWidgetItem(icon, label, listWidget_);
        listItem->setData(Qt::UserRole, QString::fromStdString(item.id));
        listItem->setToolTip(label); // needed once collapsed, when only the icon is visible
    }
}

void Sidebar::onFilterChanged(const QString& text) {
    rebuildList(text);
}

void Sidebar::onItemActivated(QListWidgetItem* item) {
    if (item == nullptr) {
        return;
    }
    emit itemActivated(item->data(Qt::UserRole).toString());
}

void Sidebar::selectItem(const QString& id) {
    for (int row = 0; row < listWidget_->count(); ++row) {
        auto* item = listWidget_->item(row);
        if (item->data(Qt::UserRole).toString() == id) {
            listWidget_->setCurrentItem(item);
            return;
        }
    }
}

int Sidebar::sidebarWidth() const {
    return width();
}

void Sidebar::setSidebarWidth(int width) {
    setFixedWidth(width);
    const bool nowCollapsed = width <= kCollapsedWidth;
    filterBox_->setVisible(!nowCollapsed);
}

void Sidebar::toggleCollapsed() {
    collapsed_ = !collapsed_;
    animation_->stop();
    animation_->setStartValue(sidebarWidth());
    animation_->setEndValue(collapsed_ ? kCollapsedWidth : kExpandedWidth);
    animation_->start();
}

} // namespace nexus::ui::shell
