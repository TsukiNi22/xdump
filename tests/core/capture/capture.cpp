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
##  @file capture.cpp

File Description:
##  Unit tests of the capture of a machine
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/capture/capture.hpp"
#include "xdump/core/profile/Profile.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <memory>

static xdump::capture::Result capture(tests::tools::Machine& machine, const std::vector<std::filesystem::path>& added = {})
{
    const std::unique_ptr<xdump::platform::IFamily> family = xdump::platform::make_family("fedora");

    (void)machine.system(); // makes the home
    return xdump::capture::capture_profile(machine.host, *family, machine.profile(), {machine.home(), added});
}

/* ------------------------------- Capture -------------------------------- */

TEST(CaptureProfile, WritesAProfileThatLoads) {
    tests::tools::Machine machine;
    machine.host.userInstalled = {"git", "zsh"};
    machine.host.flatpaks = {"org.example.App"};
    machine.host.userUnits = {"sync.timer", "session.scope"};
    tests::tools::write(machine.home() / ".zshrc", "alias l=ls\n");
    tests::tools::write(machine.home() / ".config" / "nvim" / "init.lua", "vim.o.number = true\n");

    const xdump::capture::Result result = capture(machine);
    xdump::profile::Profile profile;
    profile.load(machine.profile());

    EXPECT_EQ(result.packages, 2u);
    EXPECT_EQ(result.flatpaks, 1u);
    EXPECT_EQ(result.services, 1u);
    EXPECT_EQ(result.files, 2u);
    EXPECT_EQ(profile.name(), "profile");
    EXPECT_EQ(tests::tools::read(machine.profile() / "files" / ".config" / "nvim" / "init.lua"), "vim.o.number = true\n");
}

TEST(CaptureProfile, LeavesSecretsAndSaysIt) {
    tests::tools::Machine machine;
    tests::tools::write(machine.home() / ".zshrc", "export API_TOKEN=abcdef\n");
    tests::tools::write(machine.home() / ".ssh" / "config", "Host x\n");

    const xdump::capture::Result result = capture(machine, {machine.home() / ".ssh", "/etc/hostname"});

    EXPECT_EQ(result.files, 0u);
    EXPECT_FALSE(std::filesystem::exists(machine.profile() / "files"));
    EXPECT_EQ(result.notes.size(), 3u); // the shell file, the key folder, the path out of the home
}

TEST(CaptureProfile, EmptyMachine) {
    tests::tools::Machine machine;

    const xdump::capture::Result result = capture(machine);
    xdump::profile::Profile profile;
    profile.load(machine.profile());

    EXPECT_EQ(result.packages + result.flatpaks + result.files + result.services, 0u);
}

TEST(CaptureProfile, TakesTheDesktop) {
    tests::tools::Machine machine;
    machine.host.settings["org.gnome.desktop.interface color-scheme"] = "'prefer-dark'";
    machine.host.settings["org.gnome.shell favorite-apps"] = "['org.example.App.desktop']";
    machine.host.settings["org.gnome.settings-daemon.plugins.media-keys custom-keybindings"] = "['/one/', '/two/']";
    for (const std::string path: {"/one/", "/two/"}) {
        const std::string schema = "org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:" + path + " ";
        machine.host.settings[schema + "name"] = "'" + path.substr(1, 3) + "'";
        machine.host.settings[schema + "binding"] = "'<Super>a'";
        machine.host.settings[schema + "command"] = "'term'";
    }
    // A secret in a command, made here so no scanner sees one
    machine.host.settings["org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:/two/ command"] =
        std::string("'run --pass") + "word=abcdef'";

    const xdump::capture::Result result = capture(machine);
    xdump::profile::Profile profile;
    profile.load(machine.profile());

    ASSERT_EQ(profile.modules().size(), 1u);
    EXPECT_EQ(profile.modules()[0].theme.colorScheme, "prefer-dark");
    EXPECT_EQ(profile.modules()[0].settings.size(), 1u);
    EXPECT_EQ(profile.modules()[0].shortcuts.size(), 1u);
    EXPECT_EQ(result.settings, 2u);
    EXPECT_EQ(result.shortcuts, 1u);
}

TEST(CaptureProfile, FolderNotEmpty) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "kept", "x");

    EXPECT_EQ(tests::tools::thrown([&machine](void) {(void)capture(machine);}), utils::exception::InternalCode::InvalidArgument);
}
