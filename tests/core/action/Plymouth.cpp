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
##  @file Plymouth.cpp

File Description:
##  Tests of the theme of the boot screen
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Plymouth.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Plymouth ------------------------------- */

static const std::string Tool = "/usr/sbin/plymouth-set-default-theme";

static void prepare(tests::tools::Machine& machine, const std::string& current)
{
    machine.module("splash", "[plymouth]\ntheme = \"spinner\"\n");
    machine.listing({"splash"});
    machine.host.answers = {{Tool, {0, current + "\n", false, false}}};
}

TEST(Plymouth, SetsTheThemeAndRevertsIt) {
    tests::tools::Machine machine;
    prepare(machine, "bgrt");
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan plan = workspace.engine().apply({"splash"});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{Tool, "-R", "spinner"}));
    EXPECT_TRUE(plan.steps[0].root);
    EXPECT_TRUE(plan.risks.contains(xdump::safety::Risk::Boot));
    EXPECT_TRUE(workspace.run(plan, "test-host", {}).ok());

    machine.host.answers = {{Tool, {0, "spinner\n", false, false}}};
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    EXPECT_TRUE(workspace.engine().apply({"splash"}).steps.empty());

    EXPECT_TRUE(workspace.run(workspace.engine().revert({"splash"}), "test-host", {}).ok());
    EXPECT_TRUE(machine.host.asked("root: " + Tool + " -R bgrt"));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Plymouth, RevertLeavesAThemeChangedSince) {
    tests::tools::Machine machine;
    prepare(machine, "bgrt");
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"splash"}), "test-host", {});
    machine.host.answers = {{Tool, {0, "details\n", false, false}}};

    const xdump::plan::Plan plan = workspace.engine().revert({"splash"});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
}

TEST(Plymouth, SkippedWhenNotInstalled) {
    tests::tools::Machine machine;
    prepare(machine, "bgrt");
    machine.host.answers = {{Tool, {127, "", false, false}}};
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"splash"});

    EXPECT_TRUE(plan.steps.empty());
    EXPECT_EQ(plan.notices.size(), 1u);
}

TEST(Plymouth, AFailedRebuildIsPartlyAndRunAgain) {
    tests::tools::Machine machine;
    prepare(machine, "bgrt");
    machine.host.failing = Tool;
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    EXPECT_FALSE(workspace.run(workspace.engine().apply({"splash"}), "test-host", {}).ok());

    // The theme was set, the initramfs was not rebuilt
    machine.host.answers = {{Tool, {0, "spinner\n", false, false}}};
    machine.host.failing.clear();
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);
    EXPECT_TRUE(workspace.run(workspace.engine().apply({"splash"}), "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
}
