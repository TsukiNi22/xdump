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
##  @file session.hpp

File Description:
##  The menu on a terminal, and the runs it asks for
\**************************************************************/
#ifndef XDUMP_SESSION_H
    #define XDUMP_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                      // _nodiscard
    #include "../../core/workspace/Workspace.hpp"   // xdump::workspace::Workspace
    #include "../cli/commands.hpp"                  // xdump::cli::Io
    #include "Menu.hpp"                             // xdump::tty::Action
    #include <x/term/tui/terminal/capabilities.hpp> // x::term::Capabilities
    #include <x/term/tui/terminal/ITerminal.hpp>    // x::term::ITerminal

namespace xdump::tty { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// The menu until it is left, `menu` keeping its checked modules for the next time
_nodiscard xdump::tty::Action show_menu(xdump::tty::Menu& menu, x::term::ITerminal& terminal, const x::term::Capabilities& capabilities);

// Menu, run of what it asked on the normal screen, menu again... until it is quit. Returns OK
int run_session(xdump::workspace::Workspace& workspace, x::term::ITerminal& terminal,
    const x::term::Capabilities& capabilities, xdump::cli::Io& io);

} // namespace end
#endif /* XDUMP_SESSION_H */
