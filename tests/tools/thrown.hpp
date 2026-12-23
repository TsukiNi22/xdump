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
##  @file thrown.hpp

File Description:
##  Code of the exception a call throws
\**************************************************************/
#ifndef XDUMP_THROWN_H
    #define XDUMP_THROWN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Exception
    #define _Attribute
    #include <utils/utils.hpp>  // utils::exception, _nodiscard
    #include <functional>       // std::function
    #include <optional>         // std::optional

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// nullopt: nothing thrown
_nodiscard inline std::optional<utils::exception::InternalCode> thrown(const std::function<void(void)>& call)
{
    try {
        call();
    } catch (const utils::exception::IException& e) {
        return e.getCode();
    }
    return std::nullopt;
}

} // namespace end
#endif /* XDUMP_THROWN_H */
