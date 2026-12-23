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
##  @file Files.cpp

File Description:
##  Unit tests of the Files action
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Files.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

/* -------------------------------- Files -------------------------------- */

// A module "dot" placing files/<source> at the target
static void file_module(const tests::tools::Machine& machine, const std::string& source, const std::string& target,
    const std::string& mode = "copy")
{
    machine.module("dot", "[[files]]\nsource = \"files/" + source + "\"\ntarget = \"" + target + "\"\nmode = \"" + mode + "\"\n");
    machine.listing({"dot"});
}

static void approve_and_apply(xdump::workspace::Workspace& workspace)
{
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});
}

TEST(Files, WritesAndRevertRemoves) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "zshrc", "new\n");
    file_module(machine, "zshrc", "~/.zshrc");
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});
    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].title, "write ~/.zshrc");
    EXPECT_EQ(plan.steps[0].detail, "+ new\n");
    EXPECT_FALSE(plan.steps[0].root);

    approve_and_apply(workspace);
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "new\n");
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    (void)workspace.run(workspace.engine().revert({}), "", {});
    EXPECT_FALSE(std::filesystem::exists(machine.home() / ".zshrc"));
}

TEST(Files, BacksUpAndRestores) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "zshrc", "new\n");
    tests::tools::write(machine.home() / ".zshrc", "old\n");
    file_module(machine, "zshrc", "~/.zshrc");
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_EQ(workspace.engine().apply({}).steps.size(), 2u);
    approve_and_apply(workspace);
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "new\n");

    (void)workspace.run(workspace.engine().revert({}), "", {});
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "old\n");
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Files, KeepsAsideWhatChangedSinceTheApply) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "zshrc", "new\n");
    file_module(machine, "zshrc", "~/.zshrc");
    xdump::workspace::Workspace workspace = machine.workspace();
    approve_and_apply(workspace);
    tests::tools::write(machine.home() / ".zshrc", "mine\n");

    const xdump::plan::Plan plan = workspace.engine().revert({});

    ASSERT_EQ(plan.steps.size(), 2u);
    EXPECT_EQ(plan.steps[0].operation, xdump::plan::Operation::Copy);
    ASSERT_EQ(plan.notices.size(), 1u);
    (void)workspace.run(plan, "", {});
    EXPECT_EQ(tests::tools::read(plan.steps[0].target), "mine\n");
    EXPECT_FALSE(std::filesystem::exists(machine.home() / ".zshrc"));
}

TEST(Files, LinksAndUnlinks) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "vimrc", "set nu\n");
    file_module(machine, "vimrc", "~/.vimrc", "link");
    xdump::workspace::Workspace workspace = machine.workspace();

    approve_and_apply(workspace);
    EXPECT_TRUE(std::filesystem::is_symlink(machine.home() / ".vimrc"));
    EXPECT_EQ(tests::tools::read(machine.home() / ".vimrc"), "set nu\n");

    (void)workspace.run(workspace.engine().revert({}), "", {});
    EXPECT_FALSE(std::filesystem::exists(std::filesystem::symlink_status(machine.home() / ".vimrc")));
    EXPECT_TRUE(std::filesystem::exists(machine.profile() / "files" / "vimrc"));
}

TEST(Files, AFolderGivesEveryFile) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "app" / "a", "a\n");
    tests::tools::write(machine.profile() / "files" / "app" / "sub" / "b", "b\n");
    file_module(machine, "app", "~/.config/app");
    xdump::workspace::Workspace workspace = machine.workspace();

    approve_and_apply(workspace);

    EXPECT_EQ(tests::tools::read(machine.home() / ".config" / "app" / "a"), "a\n");
    EXPECT_EQ(tests::tools::read(machine.home() / ".config" / "app" / "sub" / "b"), "b\n");
}

TEST(Files, NeverReplacesAFolderAndSaysWhatIsMissing) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "conf", "x\n");
    machine.module("dot", "[[files]]\nsource = \"files/conf\"\ntarget = \"~/conf\"\n[[files]]\nsource = \"files/none\"\ntarget = \"~/none\"\n");
    machine.listing({"dot"});
    (void)std::filesystem::create_directories(machine.home() / "conf");
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    EXPECT_TRUE(plan.steps.empty());
    ASSERT_EQ(plan.notices.size(), 2u);
    EXPECT_EQ(plan.notices[0], "dot: ~/conf is a folder, never replaced: skipped");
    EXPECT_EQ(plan.notices[1], "dot: file missing from the profile: files/none");
}

TEST(Files, SystemFilesAreWrittenAsRootAfterABackup) {
    tests::tools::Machine machine;
    tests::tools::write(machine.profile() / "files" / "motd", "hello\n");
    tests::tools::write(machine.root() / "etc" / "motd", "old\n");
    file_module(machine, "motd", "/etc/motd", "link");
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 3u);
    EXPECT_EQ(plan.steps[0].command.front(), "mkdir");
    EXPECT_EQ(plan.steps[1].command.front(), "cp");
    EXPECT_EQ(plan.steps[2].command, (std::vector<std::string>{"install", "-D", "-m", "0644", "--",
        (machine.profile() / "files/motd").string(), (machine.root() / "etc/motd").string()}));
    EXPECT_TRUE(plan.steps[2].root); // a system file is copied even when a link is asked
}

// Two modules writing ~/.zshrc, which was there before
static void two_files(const tests::tools::Machine& machine)
{
    tests::tools::write(machine.profile() / "files" / "a", "a\n");
    tests::tools::write(machine.profile() / "files" / "b", "b\n");
    tests::tools::write(machine.home() / ".zshrc", "old\n");
    machine.module("one", "[[files]]\nsource = \"files/a\"\ntarget = \"~/.zshrc\"\n");
    machine.module("two", "[[files]]\nsource = \"files/b\"\ntarget = \"~/.zshrc\"\n");
    machine.listing({"one", "two"});
}

TEST(Files, TheOriginalOfASharedFileComesBack) {
    tests::tools::Machine machine;
    two_files(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    approve_and_apply(workspace);
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "b\n");

    (void)workspace.run(workspace.engine().revert({"one"}), "", {});
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "b\n");
    (void)workspace.run(workspace.engine().revert({"two"}), "", {});
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "old\n");
}

TEST(Files, TheFileOfTheModuleStayingComesBack) {
    tests::tools::Machine machine;
    two_files(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    approve_and_apply(workspace);

    (void)workspace.run(workspace.engine().revert({"two"}), "", {});
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "a\n");
    (void)workspace.run(workspace.engine().revert({"one"}), "", {});
    EXPECT_EQ(tests::tools::read(machine.home() / ".zshrc"), "old\n");
}
