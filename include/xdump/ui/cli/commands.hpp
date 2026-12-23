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
##  @file commands.hpp

File Description:
##  Commands of the command line: each prints what it does and returns the exit code
\**************************************************************/
#ifndef XDUMP_COMMANDS_H
    #define XDUMP_COMMANDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../core/workspace/Workspace.hpp" // xdump::workspace::Workspace
    #include "Request.hpp"                        // xdump::cli::Request
    #include <string_view>                        // std::string_view
    #include <iostream>                           // std::istream, std::ostream

namespace xdump::cli { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Io {
    std::istream& in;
    std::ostream& out;
    std::ostream& err;
    bool interactive = false; // questions may be asked
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// y / yes: true, anything else or no input: false. Never asked when not interactive
_nodiscard bool ask_yes(xdump::cli::Io& io, std::string_view question);

int show_status(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io);
int show_plan(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io);
int approve_profile(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io);

// apply and revert: plan shown, approval and confirmations asked, then run
int apply_modules(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io);
int revert_modules(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io);

} // namespace end
#endif /* XDUMP_COMMANDS_H */
