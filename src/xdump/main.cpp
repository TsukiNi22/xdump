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
##  @file main.cpp

File Description:
##  Entry point of xdump
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/ui/App.hpp"
#include <exception>
#include <iostream>

_cold int main(int argc, char* argv[])
{
    xdump::ui::App app;

    try {
        app.init(argc, argv);
        app.run();
    } catch (const utils::exception::IException& e) {
        if (e.isNone() && e.getCode() == utils::exception::InternalCode::Exit) return OK;
        std::cerr << e.formated() << std::endl;
        return KO;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return KO;
    }
    return app.exit();
}
