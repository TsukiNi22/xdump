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
##  @file Desktop.cpp

File Description:
##  Tests of the theme and settings of the desktop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Desktop.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Desktop ------------------------------- */

static const std::string Toml = "[theme]\ncolor-scheme = \"prefer-dark\"\n"
    "[[settings]]\nschema = \"org.example\"\nkey = \"count\"\nvalue = 3\n"
    "[[settings]]\ndconf = \"/org/example/name\"\nvalue = \"'x'\"\n";

static const std::string Scheme = "org.gnome.desktop.interface color-scheme";

static void prepare(tests::tools::Machine& machine)
{
    machine.module("desktop", Toml);
    machine.listing({"desktop"});
    machine.host.settings[Scheme] = "'default'";
    machine.host.settings["org.example count"] = "uint32 1";
}

TEST(Desktop, SetsWhatDiffers) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    ASSERT_EQ(plan.steps.size(), 3u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"gsettings", "set", "org.gnome.desktop.interface", "color-scheme", "'prefer-dark'"}));
    EXPECT_EQ(plan.steps[2].command, (std::vector<std::string>{"dconf", "write", "/org/example/name", "'x'"}));
    EXPECT_FALSE(plan.steps[0].root);
}

TEST(Desktop, NothingToDoWhenAlreadySet) {
    tests::tools::Machine machine;
    prepare(machine);
    machine.host.settings[Scheme] = "'prefer-dark'";
    machine.host.settings["org.example count"] = "uint32 3";
    machine.host.settings["/org/example/name"] = "'x'";
    xdump::workspace::Workspace workspace = machine.workspace();

    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Applied);
    EXPECT_TRUE(workspace.engine().apply({}).steps.empty());
}

TEST(Desktop, MissingKeyIsSaidAndLeft) {
    tests::tools::Machine machine;
    machine.module("desktop", Toml);
    machine.listing({"desktop"});
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({});

    EXPECT_EQ(plan.steps.size(), 1u); // the dconf path only
    EXPECT_EQ(plan.notices.size(), 2u);
}

TEST(Desktop, RevertPutsThePreviousValuesBack) {
    tests::tools::Machine machine;
    prepare(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    (void)workspace.run(workspace.engine().apply({}), "", {});
    workspace.engine().refresh();

    (void)workspace.run(workspace.engine().revert({}), "", {});

    EXPECT_EQ(machine.host.settings[Scheme], "'default'");
    EXPECT_EQ(machine.host.settings["org.example count"], "uint32 1");
    EXPECT_FALSE(machine.host.settings.contains("/org/example/name"));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}
