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
##  @file validate.hpp

File Description:
##  Checks of the words a profile gives to commands and of its paths
\**************************************************************/
#ifndef XDUMP_VALIDATE_H
    #define XDUMP_VALIDATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Lower case letters and digits of a name, the rest as single '-'
_nodiscard std::string slug(std::string_view name);
// Lower case letters, digits, '-' and '_': module and profile names
_nodiscard bool is_identifier(std::string_view name);

// Package, flatpak, unit, schema or key name: never begins with '-' (no option injected), no space
_nodiscard bool is_token(std::string_view word);

// Relative path that stays under its folder: no "..", not absolute
_nodiscard bool is_inside(const std::filesystem::path& relative);

// True when `path` (followed through its links) is `folder` or under it
_nodiscard bool is_under(const std::filesystem::path& path, const std::filesystem::path& folder);

// Name of a variable of /etc/default/grub: "GRUB_" then capitals, digits, '_'
_nodiscard bool is_grub_name(std::string_view name);

// Value written between double quotes in a file read by a shell as root: nothing it would expand
_nodiscard bool is_grub_value(std::string_view value);

// PAM module of a line: "pam_u2f.so", never one that lets everyone in
_nodiscard bool is_pam_module(std::string_view module);

// One argument of a PAM line: printable, no space, comment or bracket
_nodiscard bool is_pam_argument(std::string_view argument);

} // namespace end
#endif /* XDUMP_VALIDATE_H */
