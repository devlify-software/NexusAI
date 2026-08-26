set(CMAKE_AUTORCC ON)

add_executable(nexus_coreqt_tests
    main.cpp
    TerminalSessionTest.cpp
    LocalizationManagerTest.cpp
    UpdateManagerTest.cpp
    PermissionManagerTest.cpp
    ${CMAKE_SOURCE_DIR}/resources/translations/translations.qrc
)

target_link_libraries(nexus_coreqt_tests
    PRIVATE
        NexusAI::Terminal
        NexusAI::Config
        NexusAI::I18n
        NexusAI::Diagnostics
        NexusAI::Security
        GTest::gtest
        Qt6::Test
        nexus_compiler_options
)

include(GoogleTest)
gtest_discover_tests(nexus_coreqt_tests
    PROPERTIES TIMEOUT 60
)
