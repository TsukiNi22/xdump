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
##  @file Grub.cpp

File Description:
##  Tests of the variables of the boot menu
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/action/Grub.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <string>

/* -------------------------------- Grub --------------------------------- */

static const std::string Original = "GRUB_TIMEOUT=5\n# comment\n";

static void prepare(tests::tools::Machine& machine)
{
    tests::tools::write(machine.root() / "etc/default/grub", Original);
    machine.module("boot", "[grub]\nGRUB_TIMEOUT = 2\nGRUB_THEME = \"/theme\"\n");
    machine.listing({"boot"});
}

static std::string defaults(const tests::tools::Machine& machine)
{
    return tests::tools::read(machine.root() / "etc/default/grub");
}

TEST(Grub, IsNeverTakenByDefaultAndNeedsTheNameOfTheComputer) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    const xdump::plan::Plan plan = workspace.engine().apply({"boot"});

    EXPECT_TRUE(workspace.engine().apply({}).steps.empty());
    EXPECT_TRUE(plan.risks.contains(xdump::safety::Risk::Boot));
    EXPECT_EQ(tests::tools::thrown([&](void) {(void)workspace.run(plan, "", {});}),
        utils::exception::InternalCode::UnauthorizedCall);
    EXPECT_TRUE(machine.host.ran.empty());
    EXPECT_EQ(defaults(machine), Original);
}

TEST(Grub, WritesTheVariablesAndRegeneratesTheMenu) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Absent);

    EXPECT_TRUE(workspace.run(workspace.engine().apply({"boot"}), "test-host", {}).ok());
    workspace.engine().refresh();

    EXPECT_EQ(defaults(machine), "GRUB_TIMEOUT=\"2\"\n# comment\nGRUB_THEME=\"/theme\"\n");
    EXPECT_TRUE(machine.host.asked("root: grub2-mkconfig -o /boot/grub2/grub.cfg"));
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    EXPECT_TRUE(workspace.engine().apply({"boot"}).steps.empty());
}

TEST(Grub, RevertPutsTheLinesBack) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"boot"}), "test-host", {});
    machine.host.ran.clear();

    EXPECT_TRUE(workspace.run(workspace.engine().revert({"boot"}), "test-host", {}).ok());

    EXPECT_EQ(defaults(machine), Original);
    EXPECT_TRUE(machine.host.asked("grub2-mkconfig"));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Grub, RevertLeavesWhatChangedSince) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"boot"}), "test-host", {});
    tests::tools::write(machine.root() / "etc/default/grub", "GRUB_TIMEOUT=\"9\"\n");

    const xdump::plan::Plan plan = workspace.engine().revert({"boot"});

    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_EQ(plan.notices[0], "boot: GRUB_TIMEOUT changed since the apply, left as it is");
}

TEST(Grub, SkippedWithoutItsFile) {
    tests::tools::Machine machine;
    machine.module("boot", "[grub]\nGRUB_TIMEOUT = 2\n");
    machine.listing({"boot"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"boot"});

    EXPECT_TRUE(plan.steps.empty());
    EXPECT_EQ(plan.notices.size(), 1u);
}

// Two boot modules of one computer
static void two_modules(tests::tools::Machine& machine, const std::string& alpha, const std::string& beta)
{
    tests::tools::write(machine.root() / "etc/default/grub", Original);
    machine.module("alpha", "[grub]\n" + alpha);
    machine.module("beta", "[grub]\n" + beta);
    machine.listing({"alpha", "beta"});
}

TEST(Grub, AFailedWriteIsNotCarriedToTheNextModule) {
    tests::tools::Machine machine;
    two_modules(machine, "GRUB_TIMEOUT = 2\n", "GRUB_THEME = \"/theme\"\n");
    machine.host.failing = "/alpha/2-grub"; // the write of the first one, after its backup
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_FALSE(workspace.run(workspace.engine().apply({"alpha", "beta"}), "test-host", {}).ok());

    EXPECT_EQ(defaults(machine), Original + "GRUB_THEME=\"/theme\"\n");
    EXPECT_TRUE(workspace.engine().journal().records("alpha").empty());
}

TEST(Grub, TwoValuesOfAVariableRevertToTheFirstOne) {
    tests::tools::Machine machine;
    two_modules(machine, "GRUB_TIMEOUT = 2\n", "GRUB_TIMEOUT = 7\n");
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"alpha", "beta"}), "test-host", {});
    EXPECT_EQ(defaults(machine), "GRUB_TIMEOUT=\"7\"\n# comment\n");

    (void)workspace.run(workspace.engine().revert({"beta"}), "test-host", {});
    EXPECT_EQ(defaults(machine), "GRUB_TIMEOUT=\"2\"\n# comment\n");
    (void)workspace.run(workspace.engine().revert({"alpha"}), "test-host", {});
    EXPECT_EQ(defaults(machine), Original);
}

TEST(Grub, AFailedRegenerationIsPartlyAndCanBeRedone) {
    tests::tools::Machine machine;
    prepare(machine);
    machine.host.failing = "grub2-mkconfig";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_FALSE(workspace.run(workspace.engine().apply({"boot"}), "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);

    machine.host.failing.clear();
    const xdump::plan::Plan again = workspace.engine().apply({"boot"});
    ASSERT_EQ(again.steps.size(), 1u);
    EXPECT_EQ(again.steps[0].title, "regenerate the boot menu");
    EXPECT_TRUE(workspace.run(again, "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
}

TEST(Grub, AFailedRegenerationCanBeReverted) {
    tests::tools::Machine machine;
    prepare(machine);
    machine.host.failing = "grub2-mkconfig";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"boot"}), "test-host", {});

    // The menu fails again: the record stays, the module is not told reverted
    EXPECT_FALSE(workspace.run(workspace.engine().revert({"boot"}), "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Partly);

    machine.host.failing.clear();
    EXPECT_TRUE(workspace.run(workspace.engine().revert({"boot"}), "test-host", {}).ok());
    EXPECT_EQ(defaults(machine), Original);
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}
