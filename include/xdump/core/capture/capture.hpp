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
##  @file capture.hpp

File Description:
##  A profile from the current machine
\**************************************************************/
#ifndef XDUMP_CAPTURE_H
    #define XDUMP_CAPTURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "../../platform/IFamily.hpp"  // xdump::platform::IFamily
    #include "../host/IHost.hpp"           // xdump::host::IHost
    #include <filesystem>                  // std::filesystem::path
    #include <cstddef>                     // std::size_t
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace xdump::capture { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Options {
    std::filesystem::path home;
    std::vector<std::filesystem::path> added; // files or folders of the home, on top of the known dotfiles
};

struct Result {
    std::size_t packages = 0;
    std::size_t flatpaks = 0;
    std::size_t services = 0;
    std::size_t files = 0;
    std::size_t settings = 0;  // of the desktop, the theme included
    std::size_t shortcuts = 0;
    std::vector<std::string> notes; // what was left out, and why
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * A new profile in `folder`, missing or empty, from the packages asked for, the flatpaks, the services of
 * the user, the known dotfiles and the desktop. Reads the machine only. Secrets are left out.
 * Throws InvalidArgument: folder not empty, Write
*/
_nodiscard xdump::capture::Result capture_profile(xdump::host::IHost& host, const xdump::platform::IFamily& family,
    const std::filesystem::path& folder, const xdump::capture::Options& options);

} // namespace end
#endif /* XDUMP_CAPTURE_H */
