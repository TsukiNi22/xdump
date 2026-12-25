cmake_minimum_required(VERSION 3.20)
set(TARGET xdump)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 1.1.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XDUMP_STABLE_RELEASE "Channel as stable release" OFF)
option(BUILD_TESTS "Build unit tests" OFF)
option(XDUMP_GUI "Window of xdump (Qt 6), when Qt is found" ON)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY) # -D to build out of the source tree
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
endif()
add_compile_definitions(XDUMP_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
set(X_COMPONENTS app term suite security)
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_term) # fakes of the tests
endif()
find_package(libx 0.8 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS} OPTIONAL_COMPONENTS design ui) # Shared parts of the x applications

set(XDUMP_WITH_GUI OFF)
if(XDUMP_GUI)
    find_package(Qt6 6.5 QUIET COMPONENTS Core Gui Widgets) # Window of xdump
    if(Qt6_FOUND AND TARGET x::ui)
        set(XDUMP_WITH_GUI ON)
    else()
        message(STATUS "Window of xdump skipped: Qt 6 or x::ui not found")
    endif()
endif()

# Ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC
    # Entry
    src/xdump/main.cpp
)

set(SRC_CORE
    ## Core (sub-part: profile)
    src/xdump/core/profile/Profile.cpp
    src/xdump/core/profile/reader.cpp
    src/xdump/core/profile/editor.cpp

    ## Core (sub-part: safety)
    src/xdump/core/safety/validate.cpp
    src/xdump/core/safety/secrets.cpp
    src/xdump/core/safety/Trust.cpp
    src/xdump/core/safety/diff.cpp
    src/xdump/core/safety/risk.cpp
    src/xdump/core/safety/walk.cpp

    ## Core (sub-part: action)
    src/xdump/core/action/Packages.cpp
    src/xdump/core/action/Shortcuts.cpp
    src/xdump/core/action/Services.cpp
    src/xdump/core/action/actions.cpp
    src/xdump/core/action/claims.cpp
    src/xdump/core/action/Flatpak.cpp
    src/xdump/core/action/Desktop.cpp
    src/xdump/core/action/Script.cpp
    src/xdump/core/action/Files.cpp
    src/xdump/core/action/BootOrder.cpp
    src/xdump/core/action/Plymouth.cpp
    src/xdump/core/action/Grub.cpp
    src/xdump/core/action/Udev.cpp
    src/xdump/core/action/edit.cpp
    src/xdump/core/action/Pam.cpp

    ## Core (sub-part: plan)
    src/xdump/core/plan/Context.cpp
    src/xdump/core/plan/Journal.cpp
    src/xdump/core/plan/Engine.cpp
    src/xdump/core/plan/Runner.cpp
    src/xdump/core/plan/Plan.cpp

    ## Core (sub-part: workspace)
    src/xdump/core/workspace/Workspace.cpp
    src/xdump/core/workspace/Settings.cpp

    ## Core (sub-part: sync)
    src/xdump/core/sync/bundle.cpp
    src/xdump/core/sync/folder.cpp
    src/xdump/core/sync/git.cpp

    ## Core (sub-part: capture)
    src/xdump/core/capture/capture.cpp
    src/xdump/core/capture/gnome.cpp

    ## Core (sub-part: gnome)
    src/xdump/core/gnome/gsettings.cpp

    ## Platform
    src/xdump/platform/linux/fedora/Fedora.cpp
    src/xdump/platform/linux/debian/Debian.cpp
    src/xdump/platform/linux/arch/Arch.cpp
    src/xdump/platform/family.cpp

    ## Helper (the only code running commands as root)
    src/xdump/helper/SystemHost.cpp
)

set(SRC_UI
    ## Ui (sub-part: cli)
    src/xdump/ui/cli/commands.cpp
    src/xdump/ui/cli/transfer.cpp
    src/xdump/ui/cli/Request.cpp
    src/xdump/ui/cli/sync.cpp

    ## Ui (sub-part: tty)
    src/xdump/ui/tty/session.cpp
    src/xdump/ui/tty/Menu.cpp

    ## Ui (sub-part: app)
    src/xdump/ui/App.cpp
)

## Ui (sub-part: gui), Qt window or its absence
if(XDUMP_WITH_GUI)
    list(APPEND SRC_UI
        src/xdump/ui/gui/gui.cpp
        src/xdump/ui/gui/texts.cpp
        src/xdump/ui/gui/dialogs.cpp
        src/xdump/ui/gui/Tasks.cpp
        src/xdump/ui/gui/ModulesPage.cpp
        src/xdump/ui/gui/editor/EditorPage.cpp
        src/xdump/ui/gui/editor/fields.cpp
        src/xdump/ui/gui/SyncPage.cpp
        src/xdump/ui/gui/MainWindow.cpp
    )
else()
    list(APPEND SRC_UI src/xdump/ui/gui/none.cpp)
endif()

add_library(${TARGET}_core STATIC ${SRC_CORE})
add_library(${TARGET}_ui STATIC ${SRC_UI})
add_executable(${TARGET} ${SRC})

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release (build ...)
# =========================
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET}
    VERBATIM
)

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${TARGET}_core PUBLIC
    utils::utils
    x::app
    x::security
)
target_link_libraries(${TARGET}_ui PUBLIC
    ${TARGET}_core
    x::term
    x::suite
)
if(XDUMP_WITH_GUI)
    target_link_libraries(${TARGET}_ui PUBLIC
        x::design
        x::ui
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
    )
endif()
target_link_libraries(${TARGET} PRIVATE ${TARGET}_ui)

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET}_ui)
x_build_types(${TARGET})

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
if(XDUMP_WITH_GUI)
    install(FILES packaging/${TARGET}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
endif()
install(DIRECTORY profiles/example DESTINATION ${CMAKE_INSTALL_DATADIR}/${TARGET}
    USE_SOURCE_PERMISSIONS
)

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/scripts/unregistered.cmake
    COMMENT "Sources of src/ and tests/ missing from the CMake lists"
    VERBATIM
)

# =========================
# Package Building
# =========================
# What the package workflow of the CI builds
add_custom_target(package_release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package --parallel
    VERBATIM
)

include(${libx_CMAKE_DIR}/XSetup.cmake)
x_setup_script(
    NAME ${TARGET}
    URL https://tsukini22.github.io/${TARGET}
    OUTPUT setup.sh
)

include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xdump
    STABLE ${XDUMP_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
# DEB and Arch packages list no shared library by themselves
set(XDUMP_DEB_GUI "")
set(XDUMP_ARCH_GUI "")
if(XDUMP_WITH_GUI)
    set(XDUMP_DEB_GUI "libqt6widgets6t64 | libqt6widgets6")
    set(XDUMP_ARCH_GUI qt6-base)
endif()
x_package(NAME ${TARGET} SUMMARY "Rebuilds a Linux setup from one editable profile"
    RPM curl git openssl-libs bash
    DEB curl git "libssl3 | libssl3t64" bash ${XDUMP_DEB_GUI}
    ARCH curl git openssl bash ${XDUMP_ARCH_GUI}
)
x_packaging_end()
