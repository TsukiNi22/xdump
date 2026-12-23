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
##  @file gui.hpp

File Description:
##  Qt window of xdump: whether it can open, and its run
\**************************************************************/
#ifndef XDUMP_GUI_H
    #define XDUMP_GUI_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../core/workspace/Settings.hpp"  // xdump::workspace::Settings
    #include "../../core/host/IHost.hpp"          // xdump::host::IHost
    #include <filesystem>                         // std::filesystem::path

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool gui_available(void); // built with Qt and a display to show it on
// `folder` empty: chosen in the window. Throws InvalidAction: built without Qt
int run_gui(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& folder);

} // namespace end

#endif /* XDUMP_GUI_H */
