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
##  @file sync.hpp

File Description:
##  The sync command: a git repository or a folder, shown, set, pushed and pulled
\**************************************************************/
#ifndef XDUMP_CLI_SYNC_H
    #define XDUMP_CLI_SYNC_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../../core/workspace/Settings.hpp" // xdump::workspace::Settings
    #include "../../core/host/IHost.hpp"         // xdump::host::IHost
    #include "commands.hpp"                      // xdump::cli::Io
    #include "Request.hpp"                       // xdump::cli::Request
    #include <filesystem>                        // std::filesystem::path

namespace xdump::cli { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// sync [folder <path> | git <url> | off | push | pull] [--keep local|remote] [--yes].
// `state`: of xdump. Throws InvalidArgument: wrong words, and what the action throws
int sync_profile(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& profile,
    const std::filesystem::path& state, const xdump::cli::Request& request, xdump::cli::Io& io);

} // namespace end
#endif /* XDUMP_CLI_SYNC_H */
