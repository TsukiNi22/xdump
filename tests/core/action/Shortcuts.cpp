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
##  @file Shortcuts.cpp

File Description:
##  Tests of the custom shortcuts
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include "xdump/core/action/Shortcuts.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Shortcuts ------------------------------ */

static const std::string Toml = "[[shortcuts]]\nname = \"My Terminal\"\nbinding = \"<Super>Return\"\ncommand = \"term\"\n"
    "[[shortcuts]]\nname = \"Files\"\nbinding = \"<Super>e\"\ncommand = \"files\"\n";

static const std::string List = std::string(xdump::action::SHORTCUTS_SCHEMA) + " " + xdump::action::SHORTCUTS_KEY;

static std::string key_of(const std::string& name, const std::string& key)
{
    return xdump::action::SHORTCUT_SCHEMA + xdump::action::shortcut_path(name) + " " + key;
}

static void prepare(tests::tools::Machine& machine)
{
    machine.module("keys", Toml);
    machine.listing({"keys"});
    machine.host.settings[List] = "['/mine/']";
}

TEST(Shortcuts, PathIsMadeFromTheName) {
    EXPECT_TRUE(xdump::action::shortcut_path("My Terminal").ends_with("/xdump-my-terminal/"));
}

TEST(Shortcuts, AllAreAddedToTheList) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    (void)workspace.run(workspace.engine().apply({}), "", {});
    workspace.engine().refresh();

    const std::vector<std::string> paths = xdump::platform::list_items(machine.host.settings[List]);
    ASSERT_EQ(paths.size(), 3u);
    EXPECT_EQ(paths[0], "/mine/");
    EXPECT_EQ(machine.host.settings[key_of("Files", "command")], "'files'");
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);
    EXPECT_TRUE(workspace.engine().apply({}).steps.empty());
}

TEST(Shortcuts, RevertRemovesOnlyTheirs) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});
    workspace.engine().refresh();

    (void)workspace.run(workspace.engine().revert({}), "", {});

    EXPECT_EQ(xdump::platform::list_items(machine.host.settings[List]), std::vector<std::string>{"/mine/"});
    EXPECT_FALSE(machine.host.settings.contains(key_of("Files", "command")));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(Shortcuts, NoCustomShortcutsHere) {
    tests::tools::Machine machine;
    machine.module("keys", Toml);
    machine.listing({"keys"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    EXPECT_TRUE(plan.steps.empty());
    EXPECT_EQ(plan.notices.size(), 1u);
}

TEST(Shortcuts, AFailedShortcutIsNotListed) {
    tests::tools::Machine machine;
    machine.module("one", "[[shortcuts]]\nname = \"Files\"\nbinding = \"<Super>e\"\ncommand = \"files\"\n");
    machine.module("two", "[[shortcuts]]\nname = \"My Terminal\"\nbinding = \"<Super>Return\"\ncommand = \"term\"\n");
    machine.listing({"one", "two"});
    machine.host.settings[List] = "['/mine/']";
    machine.host.failing = "command 'files'";
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();

    EXPECT_FALSE(workspace.run(workspace.engine().apply({}), "", {}).ok());
    EXPECT_EQ(xdump::platform::list_items(machine.host.settings[List]),
        (std::vector<std::string>{"/mine/", xdump::action::shortcut_path("My Terminal")}));

    machine.host.failing.clear();
    workspace.engine().refresh();
    EXPECT_TRUE(workspace.run(workspace.engine().apply({}), "", {}).ok());
    EXPECT_EQ(xdump::platform::list_items(machine.host.settings[List]).size(), 3u);
}
