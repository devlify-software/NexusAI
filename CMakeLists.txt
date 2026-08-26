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
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Test)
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
add_subdirectory(app)

if(NEXUS_BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()

message(STATUS "NexusAI ${PROJECT_VERSION} — build type: ${CMAKE_BUILD_TYPE}")

# ---------------------------------------------------------------------------
# Installation & CPack Packaging (.deb, .tar.gz, Windows ZIP/NSIS)
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS NexusAI DESTINATION ${CMAKE_INSTALL_BINDIR})

set(CPACK_PACKAGE_NAME "nexusai")
set(CPACK_PACKAGE_VENDOR "NexusAI Development Team")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "NexusAI — Enterprise Autonomous AI Desktop Workspace")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "sadeeeq <support@nexusai.dev>")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "sadeeeq <support@nexusai.dev>")
set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_GENERATOR "DEB;TGZ;ZIP")

include(CPack)
