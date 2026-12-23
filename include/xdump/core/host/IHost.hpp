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
##  @file IHost.hpp

File Description:
##  Everything the core runs goes through here: reads, changes, changes as root
\**************************************************************/
#ifndef XDUMP_IHOST_H
    #define XDUMP_IHOST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include <x/app/privilege/Privilege.hpp> // x::app::PrivilegedResult, OutputLine
    #include <x/app/process/Command.hpp>     // x::app::CommandResult
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xdump::host { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class IHost {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual x::app::CommandResult query(const std::vector<std::string>& command) = 0; // reads only
        _nodiscard virtual x::app::CommandResult run(const std::vector<std::string>& command, const x::app::OutputLine& line) = 0;
        _nodiscard virtual x::app::PrivilegedResult elevate(const std::vector<std::string>& command, const x::app::OutputLine& line) = 0; // as root
        // ----------- Destructor --------- //
        virtual ~IHost() = default;
};

} // namespace end
#endif /* XDUMP_IHOST_H */
