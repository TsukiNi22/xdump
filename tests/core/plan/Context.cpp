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
##  @file Context.cpp

File Description:
##  Unit tests of the Context of a plan
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/plan/Context.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <memory>

/* ------------------------------ Inventory ------------------------------ */

TEST(Inventory, AsksOnceUntilCleared) {
    tests::tools::FakeHost host;
    const std::unique_ptr<xdump::platform::IFamily> family = xdump::platform::make_family("fedora");
    xdump::plan::Inventory inventory;
    host.installed = {"git"};
    host.flatpaks = {"org.example.App"};

    EXPECT_TRUE(inventory.packages(host, *family).contains("git"));
    EXPECT_TRUE(inventory.flatpaks(host).contains("org.example.App"));
    host.installed.clear();
    host.flatpaks.clear();
    EXPECT_TRUE(inventory.packages(host, *family).contains("git"));
    EXPECT_TRUE(inventory.flatpaks(host).contains("org.example.App"));
    inventory.clear();
    EXPECT_TRUE(inventory.packages(host, *family).empty());
    EXPECT_TRUE(inventory.flatpaks(host).empty());
}

/* ------------------------------- Context ------------------------------- */

TEST(Context, TargetsAndTheirRights) {
    tests::tools::Machine machine;
    machine.listing({});
    xdump::workspace::Workspace workspace = machine.workspace();
    const std::unique_ptr<xdump::platform::IFamily> family = xdump::platform::make_family("fedora");
    xdump::plan::Inventory inventory;
    const xdump::plan::Context context{
        .profile = workspace.profile(),
        .family = *family,
        .host = machine.host,
        .inventory = inventory,
        .journal = workspace.engine().journal(),
        .state = machine.state(),
        .home = machine.home(),
        .systemRoot = machine.root(),
        .desktop = "gnome",
        .run = "1",
        .trusted = false,
        .keptPackages = {},
        .keptFlatpaks = {},
        .reverting = {},
        .reverted = {},
    };

    EXPECT_EQ(xdump::plan::target_path(context, "~/.zshrc"), machine.home() / ".zshrc");
    EXPECT_EQ(xdump::plan::target_path(context, "/etc/motd"), machine.root() / "etc" / "motd");
    EXPECT_EQ(xdump::plan::target_path(context, (machine.home() / "a").string()), machine.home() / "a");
    EXPECT_FALSE(xdump::plan::needs_root_path(context, machine.home() / ".zshrc"));
    EXPECT_FALSE(xdump::plan::needs_root_path(context, machine.home() / "a" / "b"));
    EXPECT_TRUE(xdump::plan::needs_root_path(context, machine.root() / "etc" / "motd"));
    EXPECT_TRUE(xdump::plan::needs_root_path(context, machine.home()));
}

TEST(Context, DesktopName) {
    EXPECT_EQ(xdump::plan::desktop_name("GNOME"), "gnome");
    EXPECT_EQ(xdump::plan::desktop_name("ubuntu:GNOME"), "gnome");
    EXPECT_EQ(xdump::plan::desktop_name(""), "");
}
