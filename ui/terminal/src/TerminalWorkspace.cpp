#include "nexus/ui/terminal/TerminalWorkspace.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/ui/terminal/TerminalTabWidget.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QDir>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <nlohmann/json.hpp>

namespace nexus::ui::terminal {

using nlohmann::json;

TerminalWorkspace::TerminalWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                                     QWidget* parent)
    : QWidget(parent), config_(std::move(config)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Terminal Shell Workspace"),
        tr("Interactive multi-tab terminal emulator shell with persistent working directory state."),
        this);
    layout->addWidget(headerWidget);

    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    tabs_->setDocumentMode(true);
    tabs_->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);

    auto* cornerNewTab = new QPushButton("+ New Tab", this);
    cornerNewTab->setObjectName("primaryBtn");
    cornerNewTab->setToolTip(tr("New Terminal Tab"));
    tabs_->setCornerWidget(cornerNewTab, Qt::TopRightCorner);

    layout->addWidget(tabs_, 1);

    connect(cornerNewTab, &QPushButton::clicked, this, &TerminalWorkspace::onNewTabRequested);
    connect(tabs_, &QTabWidget::tabCloseRequested, this, &TerminalWorkspace::onTabCloseRequested);
    connect(tabs_->tabBar(), &QTabBar::customContextMenuRequested, this,
           &TerminalWorkspace::onTabContextMenuRequested);

    restoreTabsFromConfig();
    if (tabs_->count() == 0) {
        addTab(QDir::homePath());
    }
}

TerminalWorkspace::~TerminalWorkspace() {
    persistTabDirectories();
}

void TerminalWorkspace::onNewTabRequested() {
    addTab(QDir::homePath());
    persistTabDirectories();
}

void TerminalWorkspace::onTabCloseRequested(int index) {
    auto* widget = tabs_->widget(index);
    tabs_->removeTab(index);
    delete widget;
    persistTabDirectories();
}

void TerminalWorkspace::onTabContextMenuRequested(const QPoint& pos) {
    const int index = tabs_->tabBar()->tabAt(pos);
    if (index < 0) {
        return;
    }

    QMenu menu(this);
    auto* renameAction = menu.addAction(tr("Rename Tab…"));
    auto* duplicateAction = menu.addAction(tr("Duplicate Tab (same directory)"));
    menu.addSeparator();
    auto* closeAction = menu.addAction(tr("Close Tab"));

    auto* chosen = menu.exec(tabs_->tabBar()->mapToGlobal(pos));
    if (chosen == renameAction) {
        renameTab(index);
    } else if (chosen == duplicateAction) {
        duplicateTab(index);
    } else if (chosen == closeAction) {
        onTabCloseRequested(index);
    }
}

void TerminalWorkspace::renameTab(int index) {
    bool ok = false;
    const QString newTitle = QInputDialog::getText(this, tr("Rename Tab"), tr("Title:"),
                                                    QLineEdit::Normal, tabs_->tabText(index), &ok);
    if (ok && !newTitle.trimmed().isEmpty()) {
        tabs_->setTabText(index, newTitle);
    }
}

void TerminalWorkspace::duplicateTab(int index) {
    if (auto* tab = qobject_cast<TerminalTabWidget*>(tabs_->widget(index))) {
        addTab(tab->workingDirectory());
        persistTabDirectories();
    }
}

void TerminalWorkspace::addTab(const QString& workingDirectory) {
    auto* tab = new TerminalTabWidget(workingDirectory, tabs_);
    const QString label = QDir(workingDirectory).dirName().isEmpty()
                             ? tr("Terminal")
                             : QDir(workingDirectory).dirName();
    const int index = tabs_->addTab(tab, label);
    tabs_->setCurrentIndex(index);
}

void TerminalWorkspace::persistTabDirectories() {
    json directories = json::array();
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto* tab = qobject_cast<TerminalTabWidget*>(tabs_->widget(i))) {
            directories.push_back(tab->workingDirectory().toStdString());
        }
    }
    config_->set<std::string>("terminal.tabDirectories", json(directories).dump());
    config_->save();
}

void TerminalWorkspace::restoreTabsFromConfig() {
    const auto raw = config_->get<std::string>("terminal.tabDirectories", "");
    if (raw.empty()) {
        return;
    }

    try {
        const auto directories = json::parse(raw);
        if (!directories.is_array()) {
            return;
        }
        for (const auto& dir : directories) {
            if (dir.is_string()) {
                addTab(QString::fromStdString(dir.get<std::string>()));
            }
        }
    } catch (const json::parse_error&) {
        // Corrupt/old config value — start with no restored tabs rather
        // than propagating a parse failure up into workspace construction.
    }
}

} // namespace nexus::ui::terminal
