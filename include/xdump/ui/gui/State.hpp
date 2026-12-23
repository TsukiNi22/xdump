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
##  @file State.hpp

File Description:
##  What the pages of the window share: computer, settings, texts and the profile opened
\**************************************************************/
#ifndef XDUMP_STATE_H
    #define XDUMP_STATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                     // _nodiscard
    #include "../../core/workspace/Workspace.hpp"  // xdump::workspace::Workspace
    #include "../../core/workspace/Settings.hpp"   // xdump::workspace::Settings
    #include "../../core/host/IHost.hpp"           // xdump::host::IHost
    #include <x/design/Texts.hpp>                  // x::design::Texts
    #include <filesystem>                          // std::filesystem::path
    #include <QString>                             // QString
    #include <memory>                              // std::unique_ptr
    #include <string>                              // std::string

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

struct State {
    xdump::host::IHost& host;
    xdump::workspace::Settings& settings;
    std::filesystem::path data;                               // state folder of xdump
    x::design::Texts texts;
    std::unique_ptr<xdump::workspace::Workspace> workspace;   // null: no profile opened

    // ------------ Function ---------- //
    _nodiscard inline QString tr(const char* key) const        {return QString::fromStdString(this->texts.get(key));};
    _nodiscard inline std::filesystem::path folder(void) const {return this->workspace ? this->workspace->profile().folder() : std::filesystem::path();};
};

} // namespace end

#endif /* XDUMP_STATE_H */
