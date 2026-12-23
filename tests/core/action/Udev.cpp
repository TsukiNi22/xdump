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
##  @file Udev.cpp

File Description:
##  Tests of the reload of the udev rules
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Udev.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* -------------------------------- Udev --------------------------------- */

static const std::vector<std::string> Reload = {"udevadm", "control", "--reload"};

static void prepare(tests::tools::Machine& machine)
{
    tests::tools::write(machine.profile() / "files" / "rule", "rule\n");
    machine.module("usb", "[[files]]\nsource = \"files/rule\"\ntarget = \"/etc/udev/rules.d/90-test.rules\"\n");
    machine.listing({"usb"});
}

TEST(Udev, ReloadsTheRulesAfterWritingAndRemovingThem) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan plan = workspace.engine().apply({"usb"});

    ASSERT_EQ(plan.steps.size(), 3u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
    EXPECT_EQ(plan.steps[1].command.front(), "install");
    EXPECT_EQ(plan.steps[2].command, Reload);
    EXPECT_TRUE(workspace.run(plan, "test-host", {}).ok());
    EXPECT_EQ(workspace.engine().journal().records("usb").size(), 2u);
    EXPECT_TRUE(workspace.engine().apply({"usb"}).steps.empty());

    const xdump::plan::Plan revert = workspace.engine().revert({"usb"});

    ASSERT_EQ(revert.steps.size(), 2u);
    EXPECT_EQ(revert.steps[0].command.front(), "rm");
    EXPECT_EQ(revert.steps[1].command, Reload);
    EXPECT_TRUE(workspace.run(revert, "test-host", {}).ok());
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Udev, NothingWithoutARule) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();

    for (const xdump::plan::Step& step: workspace.engine().apply({}).steps)
        EXPECT_NE(step.command, Reload);
}

TEST(Udev, AFailedReloadIsRunAgain) {
    tests::tools::Machine machine;
    prepare(machine);
    machine.host.failing = "udevadm";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    EXPECT_FALSE(workspace.run(workspace.engine().apply({"usb"}), "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);

    machine.host.failing.clear();
    const xdump::plan::Plan again = workspace.engine().apply({"usb"});

    ASSERT_EQ(again.steps.size(), 1u);
    EXPECT_EQ(again.steps[0].command, Reload);
}
