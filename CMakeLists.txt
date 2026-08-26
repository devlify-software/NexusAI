cmake_minimum_required(VERSION 3.24)

project(NexusAI
    VERSION 0.1.0
    DESCRIPTION "Nexus AI — enterprise cross-platform AI desktop assistant"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Global build configuration
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

option(NEXUS_BUILD_TESTS "Build GoogleTest test suite" ON)
option(NEXUS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

# ---------------------------------------------------------------------------
# Shared compiler warnings / hardening (applied via INTERFACE target below)
# ---------------------------------------------------------------------------
add_library(nexus_compiler_options INTERFACE)

if(MSVC)
    target_compile_options(nexus_compiler_options INTERFACE /W4 /permissive-)
    if(NEXUS_WARNINGS_AS_ERRORS)
        target_compile_options(nexus_compiler_options INTERFACE /WX)
    endif()
else()
    target_compile_options(nexus_compiler_options INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion
    )
    if(NEXUS_WARNINGS_AS_ERRORS)
        target_compile_options(nexus_compiler_options INTERFACE -Werror)
    endif()
endif()

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Test Concurrent)
find_package(Qt6 OPTIONAL_COMPONENTS Multimedia)
find_package(SQLite3 REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
find_package(Threads REQUIRED)

qt_standard_project_setup()

# ---------------------------------------------------------------------------
# Subdirectories
# ---------------------------------------------------------------------------
add_subdirectory(core)
add_subdirectory(ui/widgets)
add_subdirectory(ui/shell)
add_subdirectory(ui/docking)
add_subdirectory(ui/chat)
add_subdirectory(ui/terminal)
add_subdirectory(ui/devtools)
add_subdirectory(ui/notifications)
add_subdirectory(ui/profile)
add_subdirectory(ui/settings)
add_subdirectory(ui/models)
add_subdirectory(ui/plugins)
add_subdirectory(ui/security)
add_subdirectory(ui/automation)
add_subdirectory(ui/agents)
add_subdirectory(ui/knowledge)
add_subdirectory(ui/media)
add_subdirectory(ui/explorer)
add_subdirectory(ui/help)
add_subdirectory(app)

if(NEXUS_BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()

message(STATUS "NexusAI ${PROJECT_VERSION} — build type: ${CMAKE_BUILD_TYPE}")

# ---------------------------------------------------------------------------
# Installation & Multi-Platform CPack Packaging
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS NexusAI DESTINATION ${CMAKE_INSTALL_BINDIR})

# Install icons and desktop launcher metadata
install(FILES ${CMAKE_SOURCE_DIR}/resources/assets/icons/nexusai.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
        RENAME nexusai.png)

if(UNIX AND NOT APPLE)
    install(FILES ${CMAKE_SOURCE_DIR}/resources/assets/nexusai.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
endif()

set(CPACK_PACKAGE_NAME "NexusAI")
set(CPACK_PACKAGE_VENDOR "NexusAI Development Team")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "NexusAI — Enterprise Autonomous AI Desktop Workspace")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "sadeeeq <support@nexusai.dev>")
set(CPACK_PACKAGE_ICON "${CMAKE_SOURCE_DIR}/resources/assets/icons/nexusai.png")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/README.md")

# Debian (.deb)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "NexusAI Core Team <support@nexusai.dev>")
set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

# RedHat (.rpm)
set(CPACK_RPM_PACKAGE_SUMMARY "NexusAI Autonomous AI Desktop Environment")
set(CPACK_RPM_PACKAGE_LICENSE "Proprietary / Enterprise")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Development")

# Windows (NSIS Installer)
set(CPACK_NSIS_DISPLAY_NAME "NexusAI Desktop")
set(CPACK_NSIS_PACKAGE_NAME "NexusAI Setup")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH ON)
set(CPACK_NSIS_MENU_LINKS "bin/NexusAI.exe" "NexusAI Desktop")

# macOS (DMG DragNDrop)
set(CPACK_DMG_VOLUME_NAME "NexusAI ${PROJECT_VERSION}")
set(CPACK_SYSTEM_NAME "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
endif()

include(CPack)
