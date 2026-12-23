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
##  @file Flatpak.cpp

File Description:
##  Unit tests of the Flatpak action
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Flatpak.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Flatpak ------------------------------- */

static const std::string Toml = "[flatpak]\napps = [\"org.example.One\", \"org.example.Two\"]\n";

TEST(Flatpak, AddsTheRemoteOnceThenInstalls) {
    tests::tools::Machine machine;
    machine.module("apps", Toml);
    machine.listing({"apps"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 3u);
    EXPECT_EQ(plan.steps[0].command[1], "remote-add");
    EXPECT_EQ(plan.steps[2].command.back(), "org.example.Two");
    EXPECT_FALSE(plan.steps[2].root);
}

TEST(Flatpak, InstalledOnesAreLeft) {
    tests::tools::Machine machine;
    machine.module("apps", Toml);
    machine.listing({"apps"});
    machine.host.flatpaks = {"org.example.One", "org.example.Two"};
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_TRUE(workspace.engine().apply({}).steps.empty());
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
}

TEST(Flatpak, RevertUninstallsWhatItInstalled) {
    tests::tools::Machine machine;
    machine.module("apps", Toml);
    machine.listing({"apps"});
    machine.host.flatpaks = {"org.example.One"};
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    const xdump::plan::Plan plan = workspace.engine().revert({});
    (void)workspace.run(plan, "", {});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command.back(), "org.example.Two");
    EXPECT_EQ(machine.host.flatpaks, (std::set<std::string>{"org.example.One"}));
}

TEST(Flatpak, RevertLeavesWhatAnotherModuleNeeds) {
    tests::tools::Machine machine;
    machine.module("one", "[flatpak]\napps = [\"org.example.One\"]\n");
    machine.module("two", "[flatpak]\napps = [\"org.example.One\", \"org.example.Two\"]\n");
    machine.listing({"one", "two"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan apply = workspace.engine().apply({});
    (void)workspace.run(apply, "", {});

    (void)workspace.run(workspace.engine().revert({"one"}), "", {});

    ASSERT_EQ(apply.steps.size(), 5u);
    EXPECT_EQ(apply.steps[3].command[apply.steps[3].command.size() - 3], "--or-update");
    EXPECT_TRUE(machine.host.flatpaks.contains("org.example.One"));
    (void)workspace.run(workspace.engine().revert({}), "", {});
    EXPECT_TRUE(machine.host.flatpaks.empty());
}
