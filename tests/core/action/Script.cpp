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
##  @file Script.cpp

File Description:
##  Unit tests of the Script action
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Script.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Script -------------------------------- */

// A module "custom" with the scripts
static void script_module(const tests::tools::Machine& machine, const std::vector<std::string>& scripts, const std::string& toml = "")
{
    machine.module("custom", toml);
    for (const std::string& script: scripts)
        tests::tools::write(machine.profile() / "modules" / "custom" / script, "true\n");
    machine.listing({"custom"});
}

TEST(Script, AppliesWithItsVariablesAndItsRights) {
    tests::tools::Machine machine;
    script_module(machine, {"apply.sh"}, "[script]\nroot = true\n");
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command.front(), "env");
    EXPECT_EQ(plan.steps[0].command[3], "XDUMP_FAMILY=fedora");
    EXPECT_EQ(plan.steps[0].command.back(), (machine.profile() / "modules" / "custom" / "apply.sh").string());
    EXPECT_TRUE(plan.steps[0].root);
    EXPECT_EQ(plan.steps[0].note, "no revert.sh: what this script does stays");
}

TEST(Script, StatusIsNotRunBeforeTheApproval) {
    tests::tools::Machine machine;
    script_module(machine, {"apply.sh", "status.sh"});
    machine.host.statusCode = 0;
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Unknown);
    workspace.engine().approve();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    EXPECT_TRUE(workspace.engine().apply({}).steps.empty());
    machine.host.statusCode = 1;
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Absent);
    machine.host.statusCode = 2;
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);
}

TEST(Script, WithoutStatusTheJournalTells) {
    tests::tools::Machine machine;
    script_module(machine, {"apply.sh", "revert.sh"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Unknown);
    (void)workspace.run(workspace.engine().apply({}), "", {});
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);

    const xdump::plan::Plan plan = workspace.engine().revert({});
    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].title, "run revert.sh");
}

TEST(Script, RevertWithoutScriptSaysWhatStays) {
    tests::tools::Machine machine;
    script_module(machine, {"apply.sh"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    const xdump::plan::Plan plan = workspace.engine().revert({});

    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_EQ(plan.notices[0], "custom: no revert.sh, what apply.sh did stays");
    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
}

TEST(Script, AFailedScriptIsPartlyAndRunAgain) {
    tests::tools::Machine machine;
    script_module(machine, {"apply.sh", "revert.sh"});
    machine.host.failing = "apply.sh";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_FALSE(workspace.run(workspace.engine().apply({}), "", {}).ok());

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);
    EXPECT_EQ(workspace.engine().apply({}).steps.size(), 1u);
    EXPECT_EQ(workspace.engine().revert({}).steps.size(), 1u);
}
