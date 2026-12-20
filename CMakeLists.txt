# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#
cmake_minimum_required(VERSION 3.31)

project (tictactoe-desktop VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED true)

# Tests of the sub-projects are found by `ctest --test-dir <build>`.
enable_testing()

# Include sub-projects.
add_subdirectory(core)
if (WIN32)
    add_subdirectory(win32)
endif (WIN32)
option(BUILD_GTK4 "Build the GTK4 + libadwaita frontend (Unix)" ON)
if (UNIX AND BUILD_GTK4)
    add_subdirectory(gtk4)
endif ()

# Terminal frontend (Windows 10+, Linux, macOS): hand-rolled VT escape sequences, no dependencies.
option(BUILD_TUI "Build the terminal frontend" ON)
if (BUILD_TUI)
    add_subdirectory(tui)
endif ()

# Qt Widgets frontend (Linux, Windows, macOS); built when Qt 6 Widgets and LinguistTools are found.
option(BUILD_QT6 "Build the Qt 6 Widgets frontend" ON)
if (BUILD_QT6)
    find_package(Qt6 6.5 QUIET COMPONENTS Widgets LinguistTools)
    if (Qt6_FOUND)
        add_subdirectory(qt6)
    else ()
        message(STATUS "Qt 6 Widgets not found: skipping the Qt frontend")
    endif ()
endif ()

# Packaging (Linux): `cpack -G RPM` or `cpack -G DEB` after building.
if (UNIX AND NOT APPLE)
    set(CPACK_PACKAGE_NAME "tictactoe-gtk")
    set(CPACK_PACKAGE_VENDOR "András Bögöly")
    set(CPACK_PACKAGE_CONTACT "András Bögöly")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Five-in-a-row against a computer opponent")
    set(CPACK_PACKAGE_DESCRIPTION "Tic-Tac-Toe in the gomoku style: get five marks in a row on a configurable board, playing against a heuristic computer opponent.")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_GENERATOR "RPM;DEB")

    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_RPM_PACKAGE_GROUP "Amusements/Games")
    set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
    set(CPACK_RPM_PACKAGE_AUTOREQ ON)

    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)

    include(CPack)
endif ()
