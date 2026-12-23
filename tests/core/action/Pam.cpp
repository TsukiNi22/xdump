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
##  @file Pam.cpp

File Description:
##  Tests of the lines added to the PAM services
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Pam.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

/* --------------------------------- Pam --------------------------------- */

static const std::string Original = "#%PAM-1.0\nauth       include      system-auth\naccount include system-auth\n";

static const std::string Added = "#%PAM-1.0\nauth sufficient pam_u2f.so cue\n"
    "auth       include      system-auth\naccount include system-auth\n";

static void prepare(tests::tools::Machine& machine)
{
    machine.module("key", "[[pam]]\nservice = \"sudo\"\nmodule = \"pam_u2f.so\"\narguments = [\"cue\"]\n");
    machine.listing({"key"});
}

static std::filesystem::path service(const tests::tools::Machine& machine)
{
    return machine.root() / "etc/pam.d/sudo";
}

TEST(Pam, LineOfAnEntry) {
    EXPECT_EQ(xdump::action::pam_line({"sudo", "optional", "pam_a.so", {}}), "auth optional pam_a.so");
    EXPECT_EQ(xdump::action::pam_line({"sudo", "sufficient", "pam_a.so", {"x", "y=1"}}), "auth sufficient pam_a.so x y=1");
}

TEST(Pam, AddsTheLineBeforeTheFirstRuleAndRevertsIt) {
    tests::tools::Machine machine;
    prepare(machine);
    tests::tools::write(service(machine), Original);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan plan = workspace.engine().apply({"key"});

    EXPECT_TRUE(plan.risks.contains(xdump::safety::Risk::Login));
    EXPECT_TRUE(workspace.run(plan, "test-host", {}).ok());
    workspace.engine().refresh();
    EXPECT_EQ(tests::tools::read(service(machine)), Added);
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    EXPECT_TRUE(workspace.engine().apply({"key"}).steps.empty());

    EXPECT_TRUE(workspace.run(workspace.engine().revert({"key"}), "test-host", {}).ok());
    EXPECT_EQ(tests::tools::read(service(machine)), Original);
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Pam, ForgetsLinesAlreadyGone) {
    tests::tools::Machine machine;
    prepare(machine);
    tests::tools::write(service(machine), Original);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"key"}), "test-host", {});
    tests::tools::write(service(machine), Original);

    const xdump::plan::Plan plan = workspace.engine().revert({"key"});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Forget);
}

TEST(Pam, NeverEditsALinkNorCreatesAService) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan missing = workspace.engine().apply({"key"});
    tests::tools::write(machine.root() / "etc/elsewhere", Original);
    (void)std::filesystem::create_directories(service(machine).parent_path());
    std::filesystem::create_symlink(machine.root() / "etc/elsewhere", service(machine));
    const xdump::plan::Plan linked = workspace.engine().apply({"key"});

    EXPECT_TRUE(missing.steps.empty());
    EXPECT_EQ(missing.notices.size(), 1u);
    EXPECT_TRUE(linked.steps.empty());
    ASSERT_EQ(linked.notices.size(), 1u);
    EXPECT_NE(linked.notices[0].find("is a link"), std::string::npos);
}

TEST(Pam, ALineOfTwoModulesStaysUntilBothAreReverted) {
    tests::tools::Machine machine;
    const std::string toml = "[[pam]]\nservice = \"sudo\"\nmodule = \"pam_u2f.so\"\narguments = [\"cue\"]\n";
    machine.module("one", toml);
    machine.module("two", toml);
    machine.listing({"one", "two"});
    tests::tools::write(service(machine), Original);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({"one", "two"}), "test-host", {});
    EXPECT_EQ(tests::tools::read(service(machine)), Added);

    (void)workspace.run(workspace.engine().revert({"one"}), "test-host", {});
    EXPECT_EQ(tests::tools::read(service(machine)), Added);
    (void)workspace.run(workspace.engine().revert({"two"}), "test-host", {});
    EXPECT_EQ(tests::tools::read(service(machine)), Original);
}
