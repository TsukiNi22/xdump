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
##  @file Packages.cpp

File Description:
##  Unit tests of the Packages action
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Packages.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Packages ------------------------------- */

static const std::string Toml = "packages = [\"zsh\", \"fd\", \"ghost\", \"nothere\"]\n"
    "[names.fd]\nfedora = \"fd-find\"\n[names.nothere]\nfedora = \"\"\n";

TEST(Packages, NamesOfTheFamily) {
    xdump::profile::Module module;
    module.packages = {"fd", "bat", "gone"};
    module.familyPackages["debian"] = {"bat", "apt-file"};
    module.names["fd"]["debian"] = "fd-find";
    module.names["gone"]["debian"] = "";
    std::vector<std::string> missing;

    EXPECT_EQ(xdump::action::module_packages(module, "debian", &missing), (std::vector<std::string>{"fd-find", "bat", "apt-file"}));
    EXPECT_EQ(missing, std::vector<std::string>{"gone"});
    EXPECT_EQ(xdump::action::module_packages(module, "arch"), (std::vector<std::string>{"fd", "bat", "gone"}));
}

TEST(Packages, PlansTheMissingOnesTheRepositoriesKnow) {
    tests::tools::Machine machine;
    machine.module("base", Toml);
    machine.listing({"base"});
    machine.host.installed = {"zsh"};
    machine.host.unknown = {"ghost"};
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"dnf", "install", "-y", "fd-find"}));
    EXPECT_TRUE(plan.steps[0].root);
    ASSERT_EQ(plan.notices.size(), 2u);
    EXPECT_EQ(plan.notices[0], "base: no package on fedora for: nothere");
    EXPECT_EQ(plan.notices[1], "base: not found in the repositories, skipped: ghost");
}

TEST(Packages, EveryModuleThatListsOneOwnsIt) {
    tests::tools::Machine machine;
    machine.module("one", "packages = [\"git\"]\n");
    machine.module("two", "packages = [\"git\"]\n");
    machine.listing({"one", "two"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_EQ(workspace.engine().apply({}).steps.size(), 2u);
    (void)workspace.run(workspace.engine().apply({}), "", {});

    EXPECT_EQ(workspace.engine().journal().records("one").size(), 1u);
    EXPECT_EQ(workspace.engine().journal().records("two").size(), 1u);
}

TEST(Packages, RevertRemovesOnlyWhatItInstalled) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"zsh\", \"tmux\"]\n");
    machine.listing({"base"});
    machine.host.installed = {"zsh"};
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    const xdump::plan::Plan plan = workspace.engine().revert({});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"dnf", "remove", "-y", "tmux"}));
    EXPECT_FALSE(plan.steps[0].note.empty());
    (void)workspace.run(plan, "", {});
    EXPECT_TRUE(machine.host.installed.contains("zsh"));
    EXPECT_FALSE(machine.host.installed.contains("tmux"));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Packages, RevertKeepsWhatAnotherModuleNeeds) {
    tests::tools::Machine machine;
    machine.module("one", "packages = [\"git\"]\n");
    machine.module("two", "packages = [\"git\", \"tmux\"]\n");
    machine.listing({"one", "two"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    const xdump::plan::Plan plan = workspace.engine().revert({"one"});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].module, "one");
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_EQ(plan.notices[0], "one: kept, another applied module needs: git");

    (void)workspace.run(plan, "", {});
    (void)workspace.run(workspace.engine().revert({}), "", {});
    EXPECT_TRUE(machine.host.installed.empty());
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Packages, RevertOfPackagesAlreadyRemoved) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"tmux\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});
    machine.host.installed.clear();
    workspace.engine().refresh();

    const xdump::plan::Plan plan = workspace.engine().revert({});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
}

TEST(Packages, ASharedPackageLeavesWithItsLastOwner) {
    tests::tools::Machine machine;
    machine.module("one", "packages = [\"git\"]\n");
    machine.module("two", "packages = [\"git\"]\n");
    machine.listing({"one", "two"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});

    (void)workspace.run(workspace.engine().revert({"two"}), "", {});
    EXPECT_TRUE(machine.host.installed.contains("git"));

    (void)workspace.run(workspace.engine().revert({"one"}), "", {});
    EXPECT_TRUE(machine.host.installed.empty());
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}
