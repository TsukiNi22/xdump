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
##  @file none.cpp

File Description:
##  Build without Qt: no window
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/gui.hpp"

_nodiscard bool xdump::gui::gui_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    return false;
}

int xdump::gui::run_gui(_unused xdump::host::IHost& host, _unused xdump::workspace::Settings& settings,
    _unused const std::filesystem::path& folder)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
        "xdump is built without the graphical interface: use --tty");
}
