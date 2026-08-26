#include "nexus/ui/shell/CommandPalette.hpp"
#include "nexus/ui/shell/HeaderBar.hpp"
#include "nexus/ui/shell/Sidebar.hpp"

#include "nexus/core/commands/CommandRegistry.hpp"

#include <gtest/gtest.h>

#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>

using nexus::core::commands::CommandRegistry;
using nexus::ui::shell::CommandPalette;
using nexus::ui::shell::HeaderBar;
using nexus::ui::shell::Sidebar;

namespace {

TEST(AccessibilityTest, HeaderBarSearchFieldHasAccessibleName) {
    HeaderBar header;
    auto* searchField = header.findChild<QLineEdit*>();
    ASSERT_NE(searchField, nullptr);
    EXPECT_FALSE(searchField->accessibleName().isEmpty());
}

TEST(AccessibilityTest, HeaderBarButtonsHaveAccessibleNames) {
    HeaderBar header;
    const auto buttons = header.findChildren<QPushButton*>();
    ASSERT_GE(buttons.size(), 2);
    for (auto* button : buttons) {
        EXPECT_FALSE(button->accessibleName().isEmpty());
    }
}

TEST(AccessibilityTest, SidebarSearchAndListHaveAccessibleNames) {
    Sidebar sidebar;
    auto* filterBox = sidebar.findChild<QLineEdit*>();
    auto* listWidget = sidebar.findChild<QListWidget*>();
    ASSERT_NE(filterBox, nullptr);
    ASSERT_NE(listWidget, nullptr);
    EXPECT_FALSE(filterBox->accessibleName().isEmpty());
    EXPECT_FALSE(listWidget->accessibleName().isEmpty());
}

TEST(AccessibilityTest, SidebarListIsKeyboardFocusable) {
    Sidebar sidebar;
    auto* listWidget = sidebar.findChild<QListWidget*>();
    ASSERT_NE(listWidget, nullptr);
    EXPECT_NE(listWidget->focusPolicy(), Qt::NoFocus);
}

TEST(AccessibilityTest, CommandPaletteFieldsHaveAccessibleNames) {
    CommandRegistry registry;
    CommandPalette palette(registry);

    auto* queryField = palette.findChild<QLineEdit*>();
    auto* resultsList = palette.findChild<QListWidget*>();
    ASSERT_NE(queryField, nullptr);
    ASSERT_NE(resultsList, nullptr);
    EXPECT_FALSE(queryField->accessibleName().isEmpty());
    EXPECT_FALSE(resultsList->accessibleName().isEmpty());
}

} // namespace
