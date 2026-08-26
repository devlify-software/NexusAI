#include <QApplication>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    // Widgets (Sidebar, CommandPalette, WindowStateStore's QMainWindow, etc.)
    // require a live QApplication even under the offscreen platform.
    QApplication app(argc, argv);

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
