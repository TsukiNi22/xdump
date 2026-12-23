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
##  @file walk.hpp

File Description:
##  Files of a profile folder
\**************************************************************/
#ifndef XDUMP_WALK_H
    #define XDUMP_WALK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <vector>           // std::vector

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Files and links of a folder, relative to it and sorted, ".git" left out. Throws Read
_nodiscard std::vector<std::filesystem::path> folder_files(const std::filesystem::path& folder);

} // namespace end
#endif /* XDUMP_WALK_H */
