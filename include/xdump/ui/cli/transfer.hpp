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
##  @file transfer.hpp

File Description:
##  Commands moving a profile: export, import, capture
\**************************************************************/
#ifndef XDUMP_TRANSFER_H
    #define XDUMP_TRANSFER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../core/workspace/Workspace.hpp" // xdump::workspace::System
    #include "../../core/host/IHost.hpp"          // xdump::host::IHost
    #include "commands.hpp"                       // xdump::cli::Io
    #include "Request.hpp"                        // xdump::cli::Request
    #include <filesystem>                         // std::filesystem::path

namespace xdump::cli { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Throws InvalidArgument: wrong number of words, and what the action throws
int export_profile(const std::filesystem::path& profile, const xdump::cli::Request& request, xdump::cli::Io& io); // export <file>
int import_profile(const xdump::cli::Request& request, xdump::cli::Io& io); // import <file> <folder>
int capture_machine(xdump::host::IHost& host, const xdump::workspace::System& system, const xdump::cli::Request& request,
    xdump::cli::Io& io); // capture <folder> [path...]

} // namespace end
#endif /* XDUMP_TRANSFER_H */
