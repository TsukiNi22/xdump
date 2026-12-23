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
##  @file edit.cpp

File Description:
##  Tests of the backup and rewrite of system files
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/edit.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

/* -------------------------------- Edit --------------------------------- */

TEST(Edit, LinesAreKeptAsTheyAre) {
    EXPECT_EQ(xdump::action::text_lines("a\n\n b\n"), (std::vector<std::string>{"a", "", " b"}));
    EXPECT_EQ(xdump::action::text_lines("a"), std::vector<std::string>{"a"});
    EXPECT_TRUE(xdump::action::text_lines("").empty());
    EXPECT_EQ(xdump::action::joined_lines({"a", "", " b"}), "a\n\n b\n");
    EXPECT_EQ(xdump::action::joined_lines({}), "");
}

TEST(Edit, PlannedTextIsTheOneOfTheLastStep) {
    const tests::tools::Machine machine;
    const std::filesystem::path file = machine.root() / "file";
    xdump::plan::Plan plan;

    EXPECT_FALSE(xdump::action::planned_text(plan, file).has_value());
    tests::tools::write(file, "disk\n");
    EXPECT_EQ(xdump::action::planned_text(plan, file), "disk\n");

    xdump::plan::Step step;
    step.target = file;
    step.staged = "first\n";
    plan.steps.push_back(step);
    step.staged = "last\n";
    plan.steps.push_back(step);
    EXPECT_EQ(xdump::action::planned_text(plan, file), "last\n");

    std::filesystem::create_symlink(file, machine.root() / "link");
    EXPECT_FALSE(xdump::action::planned_text(plan, machine.root() / "link").has_value());
}

TEST(Edit, RewriteBacksUpThenWrites) {
    tests::tools::Machine machine;
    machine.listing({});
    xdump::workspace::Workspace workspace = machine.workspace();
    const std::unique_ptr<xdump::platform::IFamily> family = xdump::platform::make_family("fedora");
    xdump::plan::Inventory inventory;
    const xdump::plan::Context context{
        .profile = workspace.profile(),
        .family = *family,
        .host = machine.host,
        .inventory = inventory,
        .journal = workspace.engine().journal(),
        .state = machine.state(),
        .home = machine.home(),
        .systemRoot = machine.root(),
        .desktop = "gnome",
        .run = "1",
        .trusted = false,
        .keptPackages = {},
        .keptFlatpaks = {},
        .reverting = {},
        .reverted = {},
    };
    const xdump::action::Edit replaced = [](const std::string&) {return std::string("new\n");};
    xdump::plan::Plan system;
    xdump::plan::Plan user;

    tests::tools::write(machine.root() / "etc/a", "old\n");
    tests::tools::write(machine.home() / "a", "old\n");
    const xdump::plan::Step& written = xdump::action::rewrite_file(context, "m", machine.root() / "etc/a", replaced, system);
    (void)xdump::action::rewrite_file(context, "m", machine.home() / "a", replaced, user);

    ASSERT_EQ(system.steps.size(), 3u);
    EXPECT_TRUE(written.root);
    EXPECT_EQ(written.staged, "new\n");
    EXPECT_EQ(written.command.front(), "install");
    EXPECT_FALSE(written.detail.empty());
    ASSERT_EQ(user.steps.size(), 2u);
    EXPECT_EQ(user.steps[0].operation, xdump::plan::Operation::Copy);
    EXPECT_FALSE(user.steps[1].root);
}
