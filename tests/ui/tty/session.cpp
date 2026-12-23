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
##  @file session.cpp

File Description:
##  Unit tests of the session of the menu
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/ui/tty/session.hpp"
#include "tools/Machine.hpp"
#include <x/testkit/term/FakeTerminal.hpp>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <vector>

static void one_module(const tests::tools::Machine& machine)
{
    machine.module("base", "packages = [\"git\"]\n");
    machine.listing({"base"});
}

/* ------------------------------- Session ------------------------------- */

TEST(ShowMenu, QuitKey) {
    tests::tools::Machine machine;
    one_module(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);
    x::testkit::FakeTerminal terminal({100, 24});
    terminal.type("q");

    EXPECT_EQ(xdump::tty::show_menu(menu, terminal, {}), xdump::tty::Action::Quit);

    EXPECT_EQ(terminal.entered(), 1);
    EXPECT_EQ(terminal.left(), 1);
}

TEST(ShowMenu, ClosedInputQuits) {
    tests::tools::Machine machine;
    one_module(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    xdump::tty::Menu menu(workspace);
    x::testkit::FakeTerminal terminal({100, 24});

    EXPECT_EQ(xdump::tty::show_menu(menu, terminal, {}), xdump::tty::Action::Quit);
}

TEST(RunSession, AppliesOnTheNormalScreen) {
    tests::tools::Machine machine;
    one_module(machine);
    xdump::workspace::Workspace workspace = machine.workspace();
    x::testkit::FakeTerminal terminal({100, 24});
    std::istringstream in("y\n");
    std::ostringstream out;
    std::ostringstream err;
    xdump::cli::Io io{in, out, err, true};
    workspace.engine().approve();
    terminal.type("a");

    EXPECT_EQ(xdump::tty::run_session(workspace, terminal, {}, io), OK);

    EXPECT_EQ(machine.host.ran, std::vector<std::string>{"root: dnf install -y git"});
    EXPECT_NE(out.str().find("enter: back to the menu"), std::string::npos);
}
