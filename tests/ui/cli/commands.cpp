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
##  @file commands.cpp

File Description:
##  Unit tests of the commands of the command line
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/ui/cli/commands.hpp"
#include "tools/Machine.hpp"
#include <x/app/settings/access.hpp>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <vector>

namespace {

// The streams of a command, and what it said
struct Terminal {
    std::istringstream in;
    std::ostringstream out;
    std::ostringstream err;
    xdump::cli::Io io{in, out, err, false};

    explicit Terminal(const std::string& typed = ""): in{typed}
    {
        this->io.interactive = !typed.empty();
    }
};

} // namespace

static xdump::cli::Request request_of(const std::vector<std::string>& words, const std::vector<std::string>& flags = {})
{
    xdump::cli::Request request;

    request.words = words;
    for (const std::string& flag: flags)
        request.flags[flag] = "";
    return request;
}

static void base_profile(const tests::tools::Machine& machine)
{
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
}

static void rule_profile(const tests::tools::Machine& machine)
{
    tests::tools::write(machine.profile() / "files" / "rule", "rule\n");
    machine.module("lock", "[[files]]\nsource = \"files/rule\"\ntarget = \"/etc/udev/rules.d/90-test.rules\"\n");
    machine.listing({"lock"});
}

/* ------------------------------- Status -------------------------------- */

TEST(ShowStatus, ListsTheModules) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;

    EXPECT_EQ(xdump::cli::show_status(workspace, {}, terminal.io), OK);

    EXPECT_NE(terminal.out.str().find("not approved"), std::string::npos);
    EXPECT_NE(terminal.out.str().find("base"), std::string::npos);
}

TEST(ShowStatus, AsJson) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;
    xdump::cli::Request request;
    request.common.json = true;

    EXPECT_EQ(xdump::cli::show_status(workspace, request, terminal.io), OK);

    const x::app::Value answer = x::app::Value::parse(terminal.out.str());
    EXPECT_EQ(answer.at("trusted"), false);
    EXPECT_EQ(answer.at("modules").at(0).at("name"), "base");
}

TEST(ShowPlan, RunsNothing) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;

    EXPECT_EQ(xdump::cli::show_plan(workspace, {}, terminal.io), OK);

    EXPECT_NE(terminal.out.str().find("dnf install -y git"), std::string::npos);
    EXPECT_TRUE(machine.host.ran.empty());
}

/* -------------------------------- Trust -------------------------------- */

TEST(ApproveProfile, ShowsThenApproves) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal("y\n");

    EXPECT_EQ(xdump::cli::approve_profile(workspace, {}, terminal.io), OK);

    EXPECT_TRUE(workspace.engine().trusted());
    EXPECT_NE(terminal.out.str().find("git"), std::string::npos);
}

TEST(ApproveProfile, NotWithoutAnAnswer) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;

    EXPECT_EQ(xdump::cli::approve_profile(workspace, {}, terminal.io), KO);

    EXPECT_FALSE(workspace.engine().trusted());
}

/* -------------------------------- Apply -------------------------------- */

TEST(ApplyModules, YesNeverApprovesAProfile) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;

    EXPECT_EQ(xdump::cli::apply_modules(workspace, request_of({}, {"yes"}), terminal.io), KO);

    EXPECT_FALSE(workspace.engine().trusted());
    EXPECT_TRUE(machine.host.ran.empty());
    EXPECT_NE(terminal.err.str().find("xdump trust"), std::string::npos);
}

TEST(ApplyModules, ThenRevert) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal applied;
    Terminal reverted;
    workspace.engine().approve();

    EXPECT_EQ(xdump::cli::apply_modules(workspace, request_of({}, {"yes"}), applied.io), OK);
    EXPECT_EQ(xdump::cli::revert_modules(workspace, request_of({}, {"yes"}), reverted.io), OK);

    EXPECT_NE(applied.out.str().find("1 done, 0 failed, 0 skipped"), std::string::npos);
    EXPECT_EQ(machine.host.ran, (std::vector<std::string>{"root: dnf install -y git", "root: dnf remove -y git"}));
}

TEST(ApplyModules, NoAnswerNothingRun) {
    tests::tools::Machine machine;
    base_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal("n\n");
    workspace.engine().approve();

    EXPECT_EQ(xdump::cli::apply_modules(workspace, {}, terminal.io), KO);

    EXPECT_TRUE(machine.host.ran.empty());
}

TEST(ApplyModules, ARiskyPlanWantsTheNameOfTheComputer) {
    tests::tools::Machine machine;
    rule_profile(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal refused;
    Terminal confirmed("test-host\n");
    workspace.engine().approve();

    EXPECT_EQ(xdump::cli::apply_modules(workspace, request_of({"lock"}, {"yes"}), refused.io), KO);
    EXPECT_TRUE(machine.host.ran.empty());
    EXPECT_NE(refused.err.str().find("--confirm"), std::string::npos);

    EXPECT_EQ(xdump::cli::apply_modules(workspace, request_of({"lock"}), confirmed.io), OK);
}

TEST(ApplyModules, AFailureIsReported) {
    tests::tools::Machine machine;
    base_profile(machine);
    machine.host.failing = "install";
    xdump::workspace::Workspace workspace = machine.workspace();
    Terminal terminal;
    workspace.engine().approve();

    EXPECT_EQ(xdump::cli::apply_modules(workspace, request_of({}, {"yes"}), terminal.io), KO);

    EXPECT_NE(terminal.err.str().find("exit code 1"), std::string::npos);
}
