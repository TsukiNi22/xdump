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
##  @file diff.hpp

File Description:
##  Difference between two texts, line by line, shown before a file is replaced
\**************************************************************/
#ifndef XDUMP_DIFF_H
    #define XDUMP_DIFF_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Lines removed ("- "), added ("+ ") and their neighbours ("  "), "..." between the parts.
// Empty: same texts. Binary or very long texts: one line saying so
_nodiscard std::string line_diff(std::string_view before, std::string_view after, const std::size_t context = 2);

} // namespace end
#endif /* XDUMP_DIFF_H */
