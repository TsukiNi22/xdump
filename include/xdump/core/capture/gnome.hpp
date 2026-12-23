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
##  @file gnome.hpp

File Description:
##  What capture takes from the desktop of GNOME
\**************************************************************/

#ifndef XDUMP_GNOME_H
    #define XDUMP_GNOME_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../host/IHost.hpp"         // xdump::host::IHost
    #include "capture.hpp"               // xdump::capture::Result
    #include <x/app/settings/access.hpp> // x::app::Value

namespace xdump::capture { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * The [theme], [[settings]] and [[shortcuts]] of a module: the theme, the custom shortcuts and a few
 * preferences. Empty object: no GNOME here. A shortcut whose command holds a secret is left out
*/
_nodiscard x::app::Value capture_desktop(xdump::host::IHost& host, xdump::capture::Result& result);

} // namespace end
#endif /* XDUMP_GNOME_H */
