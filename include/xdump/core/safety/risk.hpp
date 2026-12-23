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
##  @file risk.hpp

File Description:
##  The changes that can lock the user out: boot, udev and login
\**************************************************************/
#ifndef XDUMP_RISK_H
    #define XDUMP_RISK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* ENUM */

// A plan with one of them needs a typed confirmation
enum class Risk {
    Boot,
    Udev,
    Login,
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::string risk_name(const xdump::safety::Risk risk); // "boot", "udev", "login"

// Risk of writing the absolute path, as declared in a module. nullopt: none
_nodiscard std::optional<xdump::safety::Risk> path_risk(std::string_view path);

} // namespace end
#endif /* XDUMP_RISK_H */
