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
##  @file Engine.cpp

File Description:
##  Unit tests of the Engine
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/plan/Engine.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Engine -------------------------------- */

TEST(Engine, StatesOfTheModules) {
    tests::tools::Machine machine;
    machine.module("base", "title = \"Base\"\npackages = [\"git\", \"zsh\"]\n");
    machine.module("other", "packages = [\"git\"]\n[when]\nfamily = [\"debian\"]\n");
    machine.module("empty", "");
    machine.listing({"base", "other", "empty"});
    machine.host.installed = {"git"};
    xdump::workspace::Workspace workspace = machine.workspace();

    const std::vector<xdump::plan::ModuleStatus> status = workspace.engine().status();

    ASSERT_EQ(status.size(), 3u);
    EXPECT_EQ(status[0].title, "Base");
    EXPECT_EQ(status[0].state, xdump::plan::State::Partly);
    EXPECT_EQ(status[1].state, xdump::plan::State::Skipped);
    EXPECT_EQ(status[2].state, xdump::plan::State::Unknown);
    EXPECT_EQ(xdump::plan::state_name(status[0].state), "partly");
}

TEST(Engine, TakesNeitherOptionalNorRiskyModulesByDefault) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "rule", "rule\n");
    machine.module("base", "packages = [\"git\"]\n");
    machine.module("extra", "optional = true\npackages = [\"tmux\"]\n");
    machine.module("lock", "[[files]]\nsource = \"files/rule\"\ntarget = \"/etc/udev/rules.d/90-test.rules\"\n");
    machine.listing({"base", "extra", "lock"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan all = workspace.engine().apply({});
    const xdump::plan::Plan lock = workspace.engine().apply({"lock"});

    ASSERT_EQ(all.steps.size(), 1u);
    EXPECT_TRUE(all.risks.empty());
    EXPECT_TRUE(lock.risks.contains(xdump::safety::Risk::Udev));
    EXPECT_EQ(workspace.engine().apply({"extra"}).steps.size(), 1u);
}

TEST(Engine, AddsWhatANamedModuleNeeds) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.module("top", "needs = [\"base\"]\npackages = [\"tmux\"]\n");
    machine.listing({"top", "base"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"top"});

    ASSERT_EQ(plan.steps.size(), 2u);
    EXPECT_EQ(plan.steps[0].module, "base");
    EXPECT_EQ(tests::tools::thrown([&](void) {(void)workspace.engine().apply({"none"});}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::thrown([&](void) {(void)workspace.engine().revert({"none"});}),
        utils::exception::InternalCode::InvalidArgument);
}

TEST(Engine, ARiskyScriptNeedsItsRevert) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "rule", "rule\n");
    machine.module("lock", "[[files]]\nsource = \"files/rule\"\ntarget = \"/etc/udev/rules.d/90-test.rules\"\n");
    tests::tools::write(machine.profile() / "modules" / "lock" / "apply.sh", "true\n");
    machine.listing({"lock"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"lock"});

    EXPECT_TRUE(plan.steps.empty());
    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_NE(plan.notices[0].find("needs a revert.sh"), std::string::npos);
}

TEST(Engine, ReviewListsWhatActsOnTheComputer) {
    tests::tools::Machine machine;
    machine.module("all", "packages = [\"git\"]\n[script]\nroot = true\n[flatpak]\napps = [\"org.example.App\"]\n"
        "[[services]]\nname = \"a.service\"\nscope = \"system\"\n[[files]]\nsource = \"files/a\"\ntarget = \"/etc/a\"\n");
    tests::tools::write(machine.profile() / "modules" / "all" / "apply.sh", "true\n");
    machine.listing({"all"});
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_EQ(workspace.engine().review(), (std::vector<std::string>{
        "all: runs apply.sh as root",
        "all: installs as root: git",
        "all: installs flatpaks: org.example.App",
        "all: writes /etc/a as root",
        "all: enables a.service of the system, as root",
    }));
}

TEST(Engine, AChangeOfTheProfileAsksTheApprovalAgain) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_FALSE(workspace.engine().trusted());
    workspace.engine().approve();
    EXPECT_TRUE(workspace.engine().trusted());
    machine.module("base", "packages = [\"git\", \"tmux\"]\n");
    EXPECT_FALSE(workspace.engine().trusted());
}

TEST(Engine, RevertsTheLastAppliedFirst) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.module("top", "needs = [\"base\"]\npackages = [\"tmux\"]\n");
    machine.listing({"base", "top"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    const xdump::plan::Plan all = workspace.engine().revert({});
    const xdump::plan::Plan base = workspace.engine().revert({"base"});

    ASSERT_EQ(all.steps.size(), 2u);
    EXPECT_TRUE(all.revert);
    EXPECT_EQ(all.steps[0].module, "top");
    ASSERT_EQ(base.notices.size(), 1u);
    EXPECT_EQ(base.notices[0], "top stays applied but needs: base");
}

TEST(Engine, RevertOfAModuleNeverApplied) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().revert({"base"});

    EXPECT_TRUE(plan.steps.empty());
    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_EQ(plan.notices[0], "base: nothing applied by xdump");
}
