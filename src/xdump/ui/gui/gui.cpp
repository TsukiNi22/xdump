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
##  @file gui.cpp

File Description:
##  Qt application of xdump and its window
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/keyboard.hpp"
#include "xdump/ui/gui/gui.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QApplication>
#include <cstdlib>

// One of two builds: gui.cpp, none.cpp
_nodiscard bool xdump::gui::gui_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT - variant of this build, not() of the stub
{
    return std::getenv("DISPLAY") != nullptr || std::getenv("WAYLAND_DISPLAY") != nullptr;
}

int xdump::gui::run_gui(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& folder)
{
    static char name[] = "xdump";
    static char* arguments[] = {name, nullptr};
    int count = 1;
    QApplication app(count, arguments);

    QApplication::setApplicationName("xdump");
    QApplication::setDesktopFileName("xdump");
    x::ui::Theme::apply(app, x::design::parse_mode(settings.option("theme"))); // xstyle: ignore CPP-UNCHECKED-RETURN (returns nothing)
    x::ui::install_keyboard(app);

    xdump::gui::MainWindow window(host, settings, folder);

    window.show();
    return QApplication::exec();
}
