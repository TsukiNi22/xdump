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
##  The menu on a terminal, and the runs it asks for
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/tty/session.hpp"
#include <x/term/tui/Loop.hpp>
#include <string>

xdump::tty::Action xdump::tty::show_menu(xdump::tty::Menu& menu, x::term::ITerminal& terminal,
    const x::term::Capabilities& capabilities)
{
    const x::term::Theme theme = x::term::fit_theme(x::term::dark_theme(), capabilities);
    xdump::tty::Action action = xdump::tty::Action::Quit; // kept when the input closes
    x::term::Loop loop(terminal, capabilities);

    loop.run(
        [&](const x::term::Event& event) {
            const xdump::tty::Action asked = menu.handle(event);
            if (asked == xdump::tty::Action::None) return;
            action = asked;
            loop.quit();
        },
        [&](x::term::Grid& grid) {return menu.draw(grid, theme);});
    return action;
}

int xdump::tty::run_session(xdump::workspace::Workspace& workspace, x::term::ITerminal& terminal,
    const x::term::Capabilities& capabilities, xdump::cli::Io& io)
{
    const x::term::Border border = capabilities.unicode ? x::term::Border::Rounded : x::term::Border::Ascii;
    xdump::tty::Menu menu(workspace, border);

    while (true) {
        const xdump::tty::Action action = xdump::tty::show_menu(menu, terminal, capabilities);
        if (action == xdump::tty::Action::Quit) return OK;

        // The run is on the normal screen: its questions, the password, its output
        xdump::cli::Request request;
        request.words = menu.chosen();
        try {
            if (action == xdump::tty::Action::Apply) (void)xdump::cli::apply_modules(workspace, request, io);
            else (void)xdump::cli::revert_modules(workspace, request, io);
        } catch (const utils::exception::IException& e) {
            io.err << e.formated() << std::endl;
        }
        std::string line;
        io.out << "enter: back to the menu" << std::flush;
        if (!std::getline(io.in, line)) return OK;
        menu.refresh();
    }
}
