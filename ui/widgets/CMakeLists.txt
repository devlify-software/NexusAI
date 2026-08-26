set(CMAKE_AUTOMOC ON)

add_library(nexus_ui_widgets STATIC
    src/BadgeWidget.cpp
    src/Breadcrumb.cpp
    src/EmptyStateWidget.cpp
    src/JsonTreeViewer.cpp
    src/AnimationUtils.cpp
    src/LoadingOverlay.cpp
    src/ErrorDialog.cpp
    src/AboutDialog.cpp
    include/nexus/ui/widgets/BadgeWidget.hpp
    include/nexus/ui/widgets/Breadcrumb.hpp
    include/nexus/ui/widgets/EmptyStateWidget.hpp
    include/nexus/ui/widgets/JsonTreeViewer.hpp
    include/nexus/ui/widgets/AnimationUtils.hpp
    include/nexus/ui/widgets/LoadingOverlay.hpp
    include/nexus/ui/widgets/ErrorDialog.hpp
    include/nexus/ui/widgets/AboutDialog.hpp
)

add_library(NexusAI::UiWidgets ALIAS nexus_ui_widgets)

target_include_directories(nexus_ui_widgets
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_ui_widgets
    PUBLIC
        Qt6::Core
        Qt6::Widgets
        nlohmann_json::nlohmann_json
        NexusAI::Diagnostics
    PRIVATE
        nexus_compiler_options
)
