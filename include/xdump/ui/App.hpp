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
##  @file App.hpp

File Description:
##  The program: the command line, then the command or the interface it asks for
\**************************************************************/
#ifndef XDUMP_APP_H
    #define XDUMP_APP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #define _Exception
    #include <utils/utils.hpp>                  // _cold, utils::arguments::ArgParser
    #include "../core/workspace/Settings.hpp"   // xdump::workspace::Settings
    #include "../helper/SystemHost.hpp"         // xdump::helper::SystemHost
    #include "cli/commands.hpp"                 // xdump::cli::Io
    #include "cli/Request.hpp"                  // xdump::cli::Request
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xdump::ui { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class App {
    private:
        utils::arguments::ArgParser _parser{"xdump"};
        std::vector<std::string> _argv;
        xdump::cli::Request _request;
        xdump::helper::SystemHost _host;
        int _code = OK;

        // ---------- Pre-Function -------- //
        _nodiscard std::filesystem::path profile_(const xdump::workspace::Settings& settings) const; // throws Read
        void chooseProfile_(xdump::workspace::Settings& settings, xdump::cli::Io& io) const;
        _nodiscard int doctor_(const xdump::workspace::Settings& settings, xdump::cli::Io& io) const;
        _nodiscard int command_(const xdump::workspace::Settings& settings, xdump::cli::Io& io);
        _nodiscard int transfer_(const xdump::workspace::Settings& settings, xdump::cli::Io& io); // export, import, capture
        _nodiscard int window_(xdump::workspace::Settings& settings);

    public:
        // ---------- Pre-Function -------- //
        void init(const int argc, const char* const argv[]);
        void run(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int exit(void) const {return this->_code;};
};

} // namespace end
#endif /* XDUMP_APP_H */
