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
##  @file Services.cpp

File Description:
##  Unit tests of the Services action
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Services.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Services ------------------------------- */

static const std::string Toml = "[[services]]\nname = \"podman.socket\"\n[[services]]\nname = \"sshd.service\"\nscope = \"system\"\n";

TEST(Services, OnlyTheSystemOnesNeedRoot) {
    tests::tools::Machine machine;
    machine.module("services", Toml);
    machine.listing({"services"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 2u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"systemctl", "--user", "enable", "--now", "podman.socket"}));
    EXPECT_FALSE(plan.steps[0].root);
    EXPECT_EQ(plan.steps[1].command, (std::vector<std::string>{"systemctl", "enable", "--now", "sshd.service"}));
    EXPECT_TRUE(plan.steps[1].root);
}

TEST(Services, EnabledOnesAreLeft) {
    tests::tools::Machine machine;
    machine.module("services", Toml);
    machine.listing({"services"});
    machine.host.enabled = {"podman.socket"};
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);
    EXPECT_EQ(workspace.engine().apply({}).steps.size(), 1u);
}

TEST(Services, RevertDisables) {
    tests::tools::Machine machine;
    machine.module("services", Toml);
    machine.listing({"services"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});
    (void)machine.host.enabled.erase("podman.socket"); // disabled by hand meanwhile
    workspace.engine().refresh();

    const xdump::plan::Plan plan = workspace.engine().revert({});
    (void)workspace.run(plan, "", {});

    ASSERT_EQ(plan.steps.size(), 2u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"systemctl", "disable", "--now", "sshd.service"}));
    EXPECT_EQ(plan.steps[1].operation, xdump::plan::Operation::Forget);
    EXPECT_TRUE(machine.host.enabled.empty());
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Services, AFailedEnableIsPartlyAndRunAgain) {
    tests::tools::Machine machine;
    machine.module("web", "[[services]]\nname = \"web.service\"\n");
    machine.listing({"web"});
    machine.host.failing = "enable";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_FALSE(workspace.run(workspace.engine().apply({}), "", {}).ok());
    workspace.engine().refresh();

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);
    EXPECT_EQ(workspace.engine().apply({}).steps.size(), 1u);
}
