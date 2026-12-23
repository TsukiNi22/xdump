cmake_minimum_required(VERSION 3.20)
set(TARGET xdump)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 0.2.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XDUMP_STABLE_RELEASE "Channel as stable release" OFF)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
add_compile_definitions(XDUMP_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
set(X_COMPONENTS app term suite security)
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_term) # fakes of the tests
endif()
find_package(libx 0.6 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS}) # Shared parts of the x applications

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

    ## Core (sub-part: safety)
    src/xdump/core/safety/validate.cpp
    src/xdump/core/safety/secrets.cpp
    src/xdump/core/safety/Trust.cpp
    src/xdump/core/safety/diff.cpp
    src/xdump/core/safety/risk.cpp
    src/xdump/core/safety/walk.cpp

    ## Core (sub-part: action)
    src/xdump/core/action/Packages.cpp
    src/xdump/core/action/Services.cpp
    src/xdump/core/action/actions.cpp
    src/xdump/core/action/Flatpak.cpp
    src/xdump/core/action/Script.cpp
    src/xdump/core/action/Files.cpp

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

    ## Core (sub-part: capture)
    src/xdump/core/capture/capture.cpp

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

    ## Ui (sub-part: tty)
    src/xdump/ui/tty/session.cpp
    src/xdump/ui/tty/Menu.cpp

    ## Ui (sub-part: app)
    src/xdump/ui/App.cpp
)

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
include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xdump
    STABLE ${XDUMP_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
x_package(NAME ${TARGET} SUMMARY "Rebuilds a Linux setup from one editable profile"
    RPM curl openssl-libs bash
    DEB curl "libssl3 | libssl3t64" bash
    ARCH curl openssl bash
)
x_packaging_end()
