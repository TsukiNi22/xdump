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
##  @file Plan.cpp

File Description:
##  Unit tests of the shown plan
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/plan/Plan.hpp"
#include <gtest/gtest.h>
#include <string>

/* -------------------------------- Plan --------------------------------- */

static xdump::plan::Step run_step(const std::string& module, const bool root)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = "install git";
    step.command = {"dnf", "install", "-y", "git"};
    step.root = root;
    return step;
}

TEST(Plan, ShowsEveryOperation) {
    xdump::plan::Step step = run_step("base", true);
    step.source = "/a";
    step.target = "/b";

    EXPECT_EQ(xdump::plan::shown_step(step), "dnf install -y git");
    step.operation = xdump::plan::Operation::Copy;
    EXPECT_EQ(xdump::plan::shown_step(step), "copy /a -> /b");
    step.operation = xdump::plan::Operation::Link;
    EXPECT_EQ(xdump::plan::shown_step(step), "link /b -> /a");
    step.operation = xdump::plan::Operation::Remove;
    EXPECT_EQ(xdump::plan::shown_step(step), "remove /b");
    step.operation = xdump::plan::Operation::Forget;
    EXPECT_EQ(xdump::plan::shown_step(step), "nothing to run");
}

TEST(Plan, QuotesTheWordsAShellWouldSplit) {
    xdump::plan::Step step;
    step.command = {"echo", "two words", "it's"};

    EXPECT_EQ(xdump::plan::shown_step(step), "echo 'two words' 'it'\\''s'");
}

TEST(Plan, SaysRootRisksAndNotices) {
    xdump::plan::Plan plan;
    plan.steps = {run_step("base", true)};
    plan.steps[0].note = "a note";
    plan.steps[0].detail = "+ line\n";
    plan.notices = {"base: a notice"};
    plan.risks = {xdump::safety::Risk::Boot};

    const std::string shown = xdump::plan::shown_plan(plan);

    EXPECT_TRUE(xdump::plan::needs_root(plan));
    EXPECT_NE(shown.find("\nbase\n  [root] install git\n      dnf install -y git\n"), std::string::npos);
    EXPECT_NE(shown.find("note: a note"), std::string::npos);
    EXPECT_NE(shown.find("| + line"), std::string::npos);
    EXPECT_NE(shown.find("! base: a notice"), std::string::npos);
    EXPECT_NE(shown.find("! boot changes"), std::string::npos);
    EXPECT_NE(shown.find("ask for your password"), std::string::npos);
    EXPECT_EQ(xdump::plan::shown_plan(plan, false).find("| + line"), std::string::npos);
}

TEST(Plan, AnEmptyPlanSaysSo) {
    const xdump::plan::Plan plan;

    EXPECT_FALSE(xdump::plan::needs_root(plan));
    EXPECT_EQ(xdump::plan::shown_plan(plan), "\nnothing to do\n");
}
