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
##  @file Workspace.cpp

File Description:
##  Unit tests of the Workspace
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/workspace/Workspace.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <string>
#include <vector>

/* ------------------------------ Workspace ------------------------------ */

TEST(Workspace, RunsOnlyAnApprovedProfile) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();
    const xdump::plan::Plan plan = workspace.engine().apply({});

    EXPECT_EQ(tests::tools::thrown([&](void) {(void)workspace.run(plan, "", {});}),
        utils::exception::InternalCode::UnauthorizedCall);
    EXPECT_TRUE(machine.host.ran.empty());
    workspace.engine().approve();
    EXPECT_TRUE(workspace.run(plan, "", {}).ok());
    EXPECT_EQ(machine.host.ran, std::vector<std::string>{"root: dnf install -y git"});
}

TEST(Workspace, ARiskyPlanNeedsTheNameOfTheComputer) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "rule", "rule\n");
    machine.module("lock", "[[files]]\nsource = \"files/rule\"\ntarget = \"/etc/udev/rules.d/90-test.rules\"\n");
    machine.listing({"lock"});
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan plan = workspace.engine().apply({"lock"});

    EXPECT_EQ(tests::tools::thrown([&](void) {(void)workspace.run(plan, "other", {});}),
        utils::exception::InternalCode::UnauthorizedCall);
    EXPECT_TRUE(machine.host.ran.empty());
    EXPECT_TRUE(workspace.run(plan, "test-host", {}).ok());
}

TEST(Workspace, ReloadReadsTheProfileAgain) {
    tests::tools::Machine machine;
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
    xdump::workspace::Workspace workspace = machine.workspace();
    machine.module("more", "packages = [\"tmux\"]\n");
    machine.listing({"base", "more"});

    workspace.reload();

    EXPECT_EQ(workspace.profile().modules().size(), 2u);
    EXPECT_EQ(workspace.engine().status().size(), 2u);
    EXPECT_EQ(workspace.system().host, "test-host");
}

TEST(Workspace, ChecksTheChosenProfile) {
    x::app::Doctor doctor;
    xdump::workspace::add_checks(doctor, {});

    const std::vector<x::app::Finding> findings = doctor.run();
    const auto profile = std::find_if(findings.begin(), findings.end(), [](const x::app::Finding& finding) {return finding.name == "profile";});

    ASSERT_NE(profile, findings.end());
    EXPECT_EQ(profile->result.health, x::app::Health::Warning);
}
