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
##  @file Menu.cpp

File Description:
##  Unit tests of the Menu
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/tty/Menu.hpp"
#include "tools/Machine.hpp"
#include <x/term/tui/input/KeyParser.hpp>
#include <x/term/tui/theme/Theme.hpp>
#include <x/term/grid/Grid.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

// The keys typed, the action of the last one
static xdump::tty::Action press(xdump::tty::Menu& menu, const std::string& bytes)
{
    x::term::KeyParser parser;
    std::vector<x::term::Event> events = parser.feed(bytes);
    xdump::tty::Action action = xdump::tty::Action::None;

    for (const x::term::Event& event: parser.flush())
        events.push_back(event);
    for (const x::term::Event& event: events)
        action = menu.handle(event);
    return action;
}

static std::string drawn(xdump::tty::Menu& menu)
{
    x::term::Grid grid({100, 24});

    (void)menu.draw(grid, x::term::dark_theme());
    return grid.plain();
}

static void two_modules(const tests::tools::Machine& machine)
{
    machine.module("base", "title = \"Base tools\"\npackages = [\"git\"]\n");
    machine.module("more", "packages = [\"tmux\"]\n");
    machine.listing({"base", "more"});
}

/* -------------------------------- Menu --------------------------------- */

TEST(Menu, ChoosesTheSelectedOrTheChecked) {
    tests::tools::Machine machine;
    two_modules(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    EXPECT_EQ(menu.chosen(), std::vector<std::string>{"base"});

    (void)press(menu, "\x1b[B"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    EXPECT_EQ(menu.chosen(), std::vector<std::string>{"more"});

    (void)press(menu, " ");
    (void)press(menu, "\x1b[A"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    (void)press(menu, " ");
    EXPECT_EQ(menu.chosen(), (std::vector<std::string>{"base", "more"}));
}

TEST(Menu, KeysLeaveWithTheirAction) {
    tests::tools::Machine machine;
    two_modules(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    EXPECT_EQ(press(menu, "q"), xdump::tty::Action::Quit);
    EXPECT_EQ(press(menu, "\x1b"), xdump::tty::Action::Quit);
    EXPECT_EQ(press(menu, "\x03"), xdump::tty::Action::Quit);
    EXPECT_EQ(press(menu, "a"), xdump::tty::Action::Apply);
    EXPECT_EQ(press(menu, "r"), xdump::tty::Action::Revert);
    EXPECT_TRUE(machine.host.ran.empty());
}

TEST(Menu, ShowsThePlanAndClosesIt) {
    tests::tools::Machine machine;
    two_modules(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    (void)press(menu, "p");
    EXPECT_TRUE(menu.asking());
    EXPECT_NE(drawn(menu).find("dnf install -y git"), std::string::npos);

    EXPECT_EQ(press(menu, "\x1b"), xdump::tty::Action::None);
    EXPECT_FALSE(menu.asking());
}

TEST(Menu, ApprovesOnlyWhenAccepted) {
    tests::tools::Machine machine;
    two_modules(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    (void)press(menu, "t");
    (void)press(menu, "n");
    EXPECT_FALSE(workspace.engine().trusted());

    (void)press(menu, "t");
    (void)press(menu, "y");
    EXPECT_TRUE(workspace.engine().trusted());
    EXPECT_FALSE(menu.asking());
}

TEST(Menu, DrawsTheModulesAndTheirDetails) {
    tests::tools::Machine machine;
    two_modules(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    const std::string screen = drawn(menu);

    EXPECT_NE(screen.find("[ ] base"), std::string::npos);
    EXPECT_NE(screen.find("Base tools"), std::string::npos);
    EXPECT_NE(screen.find("not approved"), std::string::npos);
    (void)press(menu, " ");
    EXPECT_NE(drawn(menu).find("[x] base"), std::string::npos);
}

TEST(Menu, AnEmptyProfileHasNothingToDo) {
    tests::tools::Machine machine;
    machine.listing({});
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);

    EXPECT_TRUE(menu.chosen().empty());
    EXPECT_EQ(press(menu, "a"), xdump::tty::Action::None);
    EXPECT_EQ(press(menu, " "), xdump::tty::Action::None);
}
