set(CMAKE_AUTOMOC ON)

add_executable(nexus_ui_tests
    main.cpp
    ShellWidgetTest.cpp
    PanelManagerTest.cpp
    ChatWorkspaceTest.cpp
    TerminalWorkspaceTest.cpp
    DevToolsWorkspaceTest.cpp
    NotificationsTest.cpp
    WidgetsTest.cpp
    AccessibilityTest.cpp
    ProfileTest.cpp
    SettingsWorkspaceTest.cpp
)

target_link_libraries(nexus_ui_tests
    PRIVATE
        NexusAI::UiShell
        NexusAI::UiDocking
        NexusAI::UiChat
        NexusAI::UiTerminal
        NexusAI::UiDevTools
        NexusAI::UiNotifications
        NexusAI::UiWidgets
        NexusAI::UiProfile
        NexusAI::UiSettings
        NexusAI::Config
        GTest::gtest
        Qt6::Test
        nexus_compiler_options
)

include(GoogleTest)
gtest_discover_tests(nexus_ui_tests
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
