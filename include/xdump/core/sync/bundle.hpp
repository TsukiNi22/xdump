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
##  @file bundle.hpp

File Description:
##  A profile as one file
\**************************************************************/
#ifndef XDUMP_BUNDLE_H
    #define XDUMP_BUNDLE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../safety/secrets.hpp"  // xdump::safety::Finding
    #include <filesystem>             // std::filesystem::path
    #include <cstddef>                // std::size_t
    #include <vector>                 // std::vector

namespace xdump::sync { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Exported {
    std::size_t files = 0;                      // in the bundle
    std::vector<xdump::safety::Finding> findings; // the file of a blocking one was left out
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * Writes the profile as one file (0600). Files taken for secrets and links are left out, ".git" too.
 * Throws InvalidArgument: not a profile or too large, Read, Write
*/
_nodiscard xdump::sync::Exported export_bundle(const std::filesystem::path& folder, const std::filesystem::path& file);

/*
 * Writes the files of a bundle into `folder`, missing or empty. The whole bundle is checked first:
 * nothing is written when it is wrong. Returns the number of files.
 * Throws InvalidArgument: folder not empty, Parser: not a bundle, Read, Write
*/
std::size_t import_bundle(const std::filesystem::path& file, const std::filesystem::path& folder);

} // namespace end
#endif /* XDUMP_BUNDLE_H */
