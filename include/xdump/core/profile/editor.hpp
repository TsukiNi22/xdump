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
##  @file editor.hpp

File Description:
##  Editing of a profile without writing TOML: modules made, changed and removed
\**************************************************************/
#ifndef XDUMP_EDITOR_H
    #define XDUMP_EDITOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Module.hpp"       // xdump::profile::Module, xdump::profile::FileEntry
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace xdump::profile { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Writes module.toml (title, description, category, needs, optional, when, packages, flatpaks, files,
// services, theme, settings, shortcuts), comments and other keys kept. A result the profile can't load is taken back.
// Throws InvalidArgument: bad name, Parser, Read, Write
void save_module(const std::filesystem::path& profile, const xdump::profile::Module& module);
// New empty module, listed last. Throws InvalidArgument: bad name or already there, Write
void create_module(const std::filesystem::path& profile, const std::string& name);
// Taken out of the profile, its folder moved into `kept`.
// Throws InvalidArgument: unknown, InvalidAction: another module needs it, Write
void remove_module(const std::filesystem::path& profile, const std::string& name, const std::filesystem::path& kept);
// Copies a file or a folder of the home into files/<module>/ of the profile.
// Throws InvalidArgument: outside of the home, a secret, or already there, Read, Write
_nodiscard xdump::profile::FileEntry add_file(const std::filesystem::path& profile, const std::string& module,
    const std::filesystem::path& file, const std::filesystem::path& home);

} // namespace end

#endif /* XDUMP_EDITOR_H */
