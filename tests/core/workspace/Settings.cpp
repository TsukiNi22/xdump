/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file Settings.cpp

File Description:
##  Unit tests of the Settings and of the search of the profile
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/workspace/Settings.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>

/* ------------------------------- Settings ------------------------------ */

TEST(Settings, NoFileChoosesNothing) {
    const x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("settings.json"));

    settings.load();

    EXPECT_TRUE(settings.profile().empty());
}

TEST(Settings, KeepsTheChosenProfile) {
    const x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("config/settings.json"));
    settings.load();
    settings.setProfile(sandbox.path("setup"));

    xdump::workspace::Settings read(sandbox.path("config/settings.json"));
    read.load();

    EXPECT_EQ(read.profile(), sandbox.path("setup"));
}

TEST(Settings, ABrokenFileIsAnError) {
    const x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("settings.json"), "{");
    xdump::workspace::Settings settings(sandbox.path("settings.json"));

    EXPECT_EQ(tests::tools::thrown([&](void) {settings.load();}), utils::exception::InternalCode::Parser);
}

/* ----------------------------- find_profile ---------------------------- */

TEST(FindProfile, TakesTheFirstGiven) {
    const x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("settings.json"));
    settings.load();
    tests::tools::write(sandbox.path("here/xdump.toml"), "name = \"here\"\n");

    EXPECT_EQ(xdump::workspace::find_profile("", "", settings, sandbox.path("here")), sandbox.path("here"));
    settings.setProfile(sandbox.path("saved"));
    EXPECT_EQ(xdump::workspace::find_profile("", "", settings, sandbox.path("here")), sandbox.path("saved"));
    EXPECT_EQ(xdump::workspace::find_profile("", "/env", settings, sandbox.path("here")), std::filesystem::path("/env"));
    EXPECT_EQ(xdump::workspace::find_profile("/asked", "/env", settings, sandbox.path("here")), std::filesystem::path("/asked"));
}

TEST(FindProfile, NoneAnywhere) {
    const x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("settings.json"));
    settings.load();

    EXPECT_EQ(tests::tools::thrown([&](void) {(void)xdump::workspace::find_profile("", "", settings, sandbox.path());}),
        utils::exception::InternalCode::Read);
}

TEST(Settings, SyncFolderOfAProfileWithDots) {
    x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("settings.json"));

    settings.setSyncFolder("/tmp/my.profile", "/tmp/copy");
    xdump::workspace::Settings read(sandbox.path("settings.json"));
    read.load();

    EXPECT_EQ(read.syncFolder("/tmp/my.profile"), "/tmp/copy");
    EXPECT_TRUE(read.syncFolder("/tmp/other").empty());

    read.setSyncFolder("/tmp/my.profile", {});
    EXPECT_TRUE(read.syncFolder("/tmp/my.profile").empty());
}

TEST(Settings, OptionsKept) {
    x::testkit::Sandbox sandbox;
    xdump::workspace::Settings settings(sandbox.path("settings.json"));

    EXPECT_TRUE(settings.option("theme").empty());
    settings.setOption("theme", "dark");
    xdump::workspace::Settings read(sandbox.path("settings.json"));
    read.load();

    EXPECT_EQ(read.option("theme"), "dark");
}
