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
##  @file Runner.cpp

File Description:
##  Unit tests of the Runner of a plan
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/plan/Runner.hpp"
#include "tools/FakeHost.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

/* ------------------------------- Runner -------------------------------- */

static xdump::plan::Step command_step(const std::string& module, const std::string& word, const bool root = false)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = word;
    step.command = {"tool", word};
    step.root = root;
    step.record = x::app::Value{{"kind", "script"}};
    return step;
}

static xdump::plan::Step file_step(const xdump::plan::Operation operation, const std::filesystem::path& source,
    const std::filesystem::path& target)
{
    xdump::plan::Step step;

    step.module = "dot";
    step.title = "file";
    step.operation = operation;
    step.source = source;
    step.target = target;
    return step;
}

static const xdump::plan::Gate Trusted{true, "", "test-host"};

TEST(Runner, TheGateRefuses) {
    xdump::plan::Plan plan;

    EXPECT_EQ(tests::tools::thrown([&](void) {xdump::plan::check_gate(plan, {false, "", "test-host"});}),
        utils::exception::InternalCode::UnauthorizedCall);
    xdump::plan::check_gate(plan, Trusted);
    plan.risks = {xdump::safety::Risk::Udev};
    EXPECT_EQ(tests::tools::thrown([&](void) {xdump::plan::check_gate(plan, Trusted);}),
        utils::exception::InternalCode::UnauthorizedCall);
    EXPECT_EQ(tests::tools::thrown([&](void) {xdump::plan::check_gate(plan, {true, "", ""});}),
        utils::exception::InternalCode::UnauthorizedCall);
    xdump::plan::check_gate(plan, {true, "test-host", "test-host"});
}

TEST(Runner, AFailureStopsItsModuleOnly) {
    const x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    xdump::plan::Journal journal(sandbox.path("journal.json"));
    xdump::plan::Runner runner(host, journal, sandbox.path("state"));
    host.failing = "bad";
    xdump::plan::Plan plan;
    plan.steps = {command_step("a", "bad"), command_step("a", "after"), command_step("b", "other")};

    const xdump::plan::Report report = runner.run(plan, Trusted, {});

    EXPECT_EQ(report.done, 1u);
    EXPECT_EQ(report.failed, 1u);
    EXPECT_EQ(report.skipped, 1u);
    EXPECT_FALSE(report.ok());
    ASSERT_EQ(report.errors.size(), 1u);
    EXPECT_EQ(report.errors[0], "a: bad: exit code 1");
    EXPECT_FALSE(journal.applied("a"));
    EXPECT_TRUE(journal.applied("b"));
}

TEST(Runner, ARefusedPasswordStopsAll) {
    const x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    xdump::plan::Journal journal(sandbox.path("journal.json"));
    xdump::plan::Runner runner(host, journal, sandbox.path("state"));
    host.refuse = true;
    xdump::plan::Plan plan;
    plan.steps = {command_step("a", "one", true), command_step("b", "two")};

    const xdump::plan::Report report = runner.run(plan, Trusted, {});

    EXPECT_TRUE(report.refused);
    EXPECT_EQ(report.skipped, 1u);
    EXPECT_EQ(report.done, 0u);
    EXPECT_TRUE(journal.modules().empty());
}

TEST(Runner, CopiesLinksAndRemoves) {
    const x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    xdump::plan::Journal journal(sandbox.path("journal.json"));
    xdump::plan::Runner runner(host, journal, sandbox.path("state"));
    tests::tools::write(sandbox.path("source"), "text\n");
    tests::tools::write(sandbox.path("gone"), "x\n");
    xdump::plan::Plan plan;
    plan.steps = {
        file_step(xdump::plan::Operation::Copy, sandbox.path("source"), sandbox.path("deep/copy")),
        file_step(xdump::plan::Operation::Link, sandbox.path("source"), sandbox.path("link")),
        file_step(xdump::plan::Operation::Remove, {}, sandbox.path("gone")),
    };

    const xdump::plan::Report report = runner.run(plan, Trusted, {});

    EXPECT_TRUE(report.ok());
    EXPECT_EQ(report.done, 3u);
    EXPECT_EQ(tests::tools::read(sandbox.path("deep/copy")), "text\n");
    EXPECT_TRUE(std::filesystem::is_symlink(sandbox.path("link")));
    EXPECT_FALSE(std::filesystem::exists(sandbox.path("gone")));
}

TEST(Runner, WritesTheStagedContentAndForgetsTheRecord) {
    const x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    xdump::plan::Journal journal(sandbox.path("journal.json"));
    xdump::plan::Runner runner(host, journal, sandbox.path("state"));
    journal.append("dot", {{"kind", "script"}});
    xdump::plan::Plan plan;
    plan.steps = {file_step(xdump::plan::Operation::Copy, sandbox.path("state/staged"), sandbox.path("out"))};
    plan.steps[0].staged = "staged\n";
    plan.steps[0].consumes = 0;

    EXPECT_TRUE(runner.run(plan, Trusted, {}).ok());
    EXPECT_EQ(tests::tools::read(sandbox.path("out")), "staged\n");
    EXPECT_FALSE(journal.applied("dot"));
}
