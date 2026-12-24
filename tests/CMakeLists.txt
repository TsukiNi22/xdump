set(TARGET unit_tests)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination

find_package(GTest REQUIRED)

# Explicit list: get_unregistered_files reports what is missing
set(SRC
    # Core (sub-part: profile)
    core/profile/Profile.cpp
    core/profile/reader.cpp
    core/profile/editor.cpp

    # Core (sub-part: safety)
    core/safety/validate.cpp
    core/safety/secrets.cpp
    core/safety/Trust.cpp
    core/safety/diff.cpp
    core/safety/risk.cpp
    core/safety/walk.cpp

    # Core (sub-part: action)
    core/action/Packages.cpp
    core/action/Shortcuts.cpp
    core/action/Services.cpp
    core/action/Flatpak.cpp
    core/action/Desktop.cpp
    core/action/Script.cpp
    core/action/Files.cpp
    core/action/BootOrder.cpp
    core/action/Plymouth.cpp
    core/action/Grub.cpp
    core/action/Udev.cpp
    core/action/edit.cpp
    core/action/Pam.cpp

    # Core (sub-part: plan)
    core/plan/Context.cpp
    core/plan/Journal.cpp
    core/plan/Engine.cpp
    core/plan/Runner.cpp
    core/plan/Plan.cpp

    # Core (sub-part: workspace)
    core/workspace/Workspace.cpp
    core/workspace/Settings.cpp

    ## Core (sub-part: sync)
    core/sync/bundle.cpp
    core/sync/folder.cpp
    core/sync/git.cpp

    ## Core (sub-part: capture)
    core/capture/capture.cpp

    # Core (sub-part: gnome)
    core/gnome/gsettings.cpp

    # Platform
    platform/family.cpp

    # Helper
    helper/SystemHost.cpp

    # Ui (sub-part: cli)
    ui/cli/commands.cpp
    ui/cli/transfer.cpp
    ui/cli/sync.cpp
    ui/cli/Request.cpp

    # Ui (sub-part: tty)
    ui/tty/session.cpp
    ui/tty/Menu.cpp
)

add_executable(${TARGET} ${SRC})
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${TARGET} PRIVATE
    ${PROJECT_NAME}_ui
    x::testkit
    x::testkit_term
    GTest::gtest
    GTest::gtest_main
)
target_compile_definitions(${TARGET} PRIVATE TESTS_PROFILES_DIR="${CMAKE_SOURCE_DIR}/profiles")
target_compile_options(${TARGET} PRIVATE -g -ggdb3)

include(GoogleTest)
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST)
