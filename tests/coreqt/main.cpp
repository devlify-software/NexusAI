#include <QCoreApplication>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    // TerminalSession uses QProcess, which needs a live QCoreApplication
    // for its async I/O signals to be delivered — but unlike the Widgets
    // tests, it needs no display/platform plugin at all, so this binary
    // runs in any headless environment without QT_QPA_PLATFORM=offscreen.
    QCoreApplication app(argc, argv);

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
