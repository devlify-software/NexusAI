#include "nexus/ui/widgets/BadgeWidget.hpp"
#include "nexus/ui/widgets/Breadcrumb.hpp"
#include "nexus/ui/widgets/EmptyStateWidget.hpp"
#include "nexus/ui/widgets/JsonTreeViewer.hpp"
#include "nexus/ui/widgets/AnimationUtils.hpp"
#include "nexus/ui/widgets/LoadingOverlay.hpp"
#include "nexus/ui/widgets/ErrorDialog.hpp"
#include "nexus/ui/widgets/AboutDialog.hpp"

#include <gtest/gtest.h>

#include <QGraphicsOpacityEffect>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTest>

#include <nlohmann/json.hpp>

using nexus::ui::widgets::BadgeWidget;
using nexus::ui::widgets::Breadcrumb;
using nexus::ui::widgets::EmptyStateWidget;
using nexus::ui::widgets::ErrorDialog;
using nexus::ui::widgets::AboutDialog;
using nexus::ui::widgets::JsonTreeViewer;
using nexus::ui::widgets::LoadingOverlay;

namespace {

TEST(BadgeWidgetTest, ConstructsWithGivenText) {
    BadgeWidget badge("Warning", BadgeWidget::Variant::Warning);
    EXPECT_EQ(badge.text(), "Warning");
    EXPECT_EQ(badge.variant(), BadgeWidget::Variant::Warning);
}

TEST(BadgeWidgetTest, SetVariantUpdatesVariant) {
    BadgeWidget badge("Info", BadgeWidget::Variant::Info);
    badge.setVariant(BadgeWidget::Variant::Critical);
    EXPECT_EQ(badge.variant(), BadgeWidget::Variant::Critical);
}

TEST(BreadcrumbTest, LastSegmentIsNotClickable) {
    Breadcrumb breadcrumb;
    breadcrumb.setSegments({"Developer Tools", "Configuration"});

    // Only one clickable segment (the non-last one) should exist as a button.
    const auto buttons = breadcrumb.findChildren<QPushButton*>();
    EXPECT_EQ(buttons.size(), 1);
    EXPECT_EQ(buttons.first()->text(), "Developer Tools");
}

TEST(BreadcrumbTest, ClickingASegmentEmitsItsIndex) {
    Breadcrumb breadcrumb;
    breadcrumb.setSegments({"A", "B", "C"});

    QSignalSpy spy(&breadcrumb, &Breadcrumb::segmentClicked);
    const auto buttons = breadcrumb.findChildren<QPushButton*>();
    ASSERT_EQ(buttons.size(), 2); // "A" and "B" are clickable, "C" is the current page

    buttons[1]->click(); // "B"
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.at(0).at(0).toInt(), 1);
}

TEST(BreadcrumbTest, ResettingSegmentsReplacesPreviousOnes) {
    Breadcrumb breadcrumb;
    breadcrumb.setSegments({"A", "B"});
    breadcrumb.setSegments({"X", "Y", "Z"});

    const auto buttons = breadcrumb.findChildren<QPushButton*>();
    EXPECT_EQ(buttons.size(), 2); // "X" and "Y" clickable, "Z" current
}

TEST(EmptyStateWidgetTest, ConstructsWithTitleAndMessage) {
    EXPECT_NO_THROW({
        EmptyStateWidget widget("No Items", "Nothing here yet.");
        (void)widget;
    });
}

TEST(EmptyStateWidgetTest, ActionButtonInvokesCallback) {
    EmptyStateWidget widget("Title", "Message");
    bool invoked = false;
    widget.setAction("Do It", [&invoked]() { invoked = true; });

    auto* button = widget.findChild<QPushButton*>();
    ASSERT_NE(button, nullptr);
    button->click();

    EXPECT_TRUE(invoked);
}

TEST(JsonTreeViewerTest, TopLevelKeysBecomeTopLevelItems) {
    JsonTreeViewer viewer;
    viewer.setJson(nlohmann::json{{"a", 1}, {"b", 2}, {"c", 3}});

    EXPECT_EQ(viewer.topLevelItemCount(), 3);
}

TEST(JsonTreeViewerTest, NestedObjectBecomesExpandableChild) {
    JsonTreeViewer viewer;
    viewer.setJson(nlohmann::json{{"section", {{"key1", "value1"}, {"key2", "value2"}}}});

    ASSERT_EQ(viewer.topLevelItemCount(), 1);
    auto* sectionItem = viewer.topLevelItem(0);
    EXPECT_EQ(sectionItem->childCount(), 2);
}

TEST(JsonTreeViewerTest, ArrayItemsAreIndexed) {
    JsonTreeViewer viewer;
    viewer.setJson(nlohmann::json{{"list", nlohmann::json::array({10, 20, 30})}});

    auto* listItem = viewer.topLevelItem(0);
    ASSERT_EQ(listItem->childCount(), 3);
    EXPECT_EQ(listItem->child(0)->text(0), "[0]");
    EXPECT_EQ(listItem->child(0)->text(1), "10");
}

TEST(JsonTreeViewerTest, StringLeafShowsWithoutQuotes) {
    JsonTreeViewer viewer;
    viewer.setJson(nlohmann::json{{"name", "NexusAI"}});

    EXPECT_EQ(viewer.topLevelItem(0)->text(1), "NexusAI");
}

TEST(JsonTreeViewerTest, RefreshingClearsPreviousContent) {
    JsonTreeViewer viewer;
    viewer.setJson(nlohmann::json{{"a", 1}, {"b", 2}});
    viewer.setJson(nlohmann::json{{"x", 1}});

    EXPECT_EQ(viewer.topLevelItemCount(), 1);
}

TEST(AnimationUtilsTest, FadeInStartsFromZeroOpacity) {
    QWidget widget;
    auto* animation = nexus::ui::widgets::animation::fadeIn(&widget, 200);

    ASSERT_NE(animation, nullptr);
    EXPECT_DOUBLE_EQ(animation->startValue().toDouble(), 0.0);
    EXPECT_DOUBLE_EQ(animation->endValue().toDouble(), 1.0);
    EXPECT_EQ(animation->duration(), 200);

    auto* effect = qobject_cast<QGraphicsOpacityEffect*>(widget.graphicsEffect());
    ASSERT_NE(effect, nullptr);
    EXPECT_DOUBLE_EQ(effect->opacity(), 0.0); // animation just started, hasn't advanced yet
}

TEST(AnimationUtilsTest, FadeOutEndsAtZeroOpacity) {
    QWidget widget;
    auto* animation = nexus::ui::widgets::animation::fadeOut(&widget, 150);

    ASSERT_NE(animation, nullptr);
    EXPECT_DOUBLE_EQ(animation->endValue().toDouble(), 0.0);
    EXPECT_EQ(animation->duration(), 150);
}

TEST(AnimationUtilsTest, FadeInInvokesOnFinishedCallback) {
    QWidget widget;
    bool invoked = false;
    nexus::ui::widgets::animation::fadeIn(&widget, 30, [&invoked]() { invoked = true; });

    // Let the short animation actually run to completion.
    QTest::qWait(200);
    EXPECT_TRUE(invoked);
}

TEST(LoadingOverlayTest, ConstructsWithGivenMessage) {
    LoadingOverlay overlay("Starting shell…");
    EXPECT_EQ(overlay.message(), "Starting shell…");
}

TEST(LoadingOverlayTest, SetMessageUpdatesMessage) {
    LoadingOverlay overlay("Initial");
    overlay.setMessage("Updated");
    EXPECT_EQ(overlay.message(), "Updated");
}

TEST(LoadingOverlayTest, SpinnerAngleAdvancesOverTime) {
    LoadingOverlay overlay("Loading…");
    const int initialAngle = overlay.spinnerAngle();

    QTest::qWait(350); // a few timer ticks at the overlay's 100ms interval

    EXPECT_NE(overlay.spinnerAngle(), initialAngle);
}

TEST(ErrorDialogTest, ConstructsWithMessageAndDetails) {
    EXPECT_NO_THROW({
        ErrorDialog dialog("Title", "Something went wrong.", "stack trace here");
        (void)dialog;
    });
}

TEST(ErrorDialogTest, DetailsHiddenByDefault) {
    ErrorDialog dialog("Title", "Message", "Technical details");
    dialog.show();
    auto* detailsView = dialog.findChild<QPlainTextEdit*>();
    ASSERT_NE(detailsView, nullptr);
    EXPECT_FALSE(detailsView->isVisible());
}

TEST(ErrorDialogTest, ToggleDetailsButtonShowsThenHidesDetails) {
    ErrorDialog dialog("Title", "Message", "Technical details");
    dialog.show(); // isVisible() on children depends on the whole ancestor
                   // chain being shown, not just their own setVisible() call
    auto* toggleButton = dialog.findChild<QPushButton*>();
    ASSERT_NE(toggleButton, nullptr);

    toggleButton->click();
    auto* detailsView = dialog.findChild<QPlainTextEdit*>();
    EXPECT_TRUE(detailsView->isVisible());

    toggleButton->click();
    EXPECT_FALSE(detailsView->isVisible());
}

TEST(ErrorDialogTest, DetailsToggleHiddenWhenNoTechnicalDetailsGiven) {
    ErrorDialog dialog("Title", "Message with no details");
    dialog.show();
    // The toggle button is the first QPushButton; with no details it
    // should be hidden rather than shown-but-useless.
    auto buttons = dialog.findChildren<QPushButton*>();
    ASSERT_FALSE(buttons.isEmpty());
    EXPECT_FALSE(buttons.first()->isVisible());
}

TEST(ErrorDialogTest, RetryCallbackAddsRetryButtonAndInvokesCallback) {
    ErrorDialog dialog("Title", "Message");
    bool retried = false;
    dialog.setRetryCallback([&retried]() { retried = true; });

    QPushButton* retryButton = nullptr;
    for (auto* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == "Retry") {
            retryButton = button;
        }
    }
    ASSERT_NE(retryButton, nullptr);

    retryButton->click();
    EXPECT_TRUE(retried);
}

TEST(ErrorDialogTest, RetryEmitsRetryRequestedSignal) {
    ErrorDialog dialog("Title", "Message");
    QSignalSpy spy(&dialog, &ErrorDialog::retryRequested);
    dialog.setRetryCallback([]() {});

    for (auto* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == "Retry") {
            button->click();
        }
    }

    EXPECT_EQ(spy.count(), 1);
}

TEST(ErrorDialogTest, NoRetryButtonWithoutCallback) {
    ErrorDialog dialog("Title", "Message");
    bool hasRetryButton = false;
    for (auto* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == "Retry") {
            hasRetryButton = true;
        }
    }
    EXPECT_FALSE(hasRetryButton);
}

TEST(AboutDialogTest, ConstructsWithAppNameAndVersion) {
    EXPECT_NO_THROW({
        AboutDialog dialog("NexusAI", "0.1.0");
        (void)dialog;
    });
}

TEST(AboutDialogTest, WindowTitleIncludesAppName) {
    AboutDialog dialog("NexusAI", "0.1.0");
    EXPECT_TRUE(dialog.windowTitle().contains("NexusAI"));
}

TEST(AboutDialogTest, HasThreeTabs) {
    AboutDialog dialog("NexusAI", "0.1.0");
    auto* tabs = dialog.findChild<QTabWidget*>();
    ASSERT_NE(tabs, nullptr);
    EXPECT_EQ(tabs->count(), 3);
}

TEST(AboutDialogTest, CloseButtonAccepts) {
    AboutDialog dialog("NexusAI", "0.1.0");
    QPushButton* closeButton = nullptr;
    for (auto* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == "Close") {
            closeButton = button;
        }
    }
    ASSERT_NE(closeButton, nullptr);
    EXPECT_TRUE(closeButton->isDefault());
}

} // namespace
