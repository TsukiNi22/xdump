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
##  @file gsettings.hpp

File Description:
##  The desktop settings of GNOME: gsettings keys and dconf paths
\**************************************************************/

#ifndef XDUMP_GSETTINGS_H
    #define XDUMP_GSETTINGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../../core/host/IHost.hpp" // xdump::host::IHost
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xdump::platform { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * A setting is a key of a gsettings schema ("schema:/path/" for a relocatable one), or a dconf path as
 * `key` when `schema` is empty. Values are the text of GVariant, as both tools print them.
*/

// nullopt: no such key on this machine. Empty: a dconf path never written
_nodiscard std::optional<std::string> read_setting(xdump::host::IHost& host, const std::string& schema, const std::string& key);
_nodiscard std::vector<std::string> write_command(const std::string& schema, const std::string& key, const std::string& value);
_nodiscard std::vector<std::string> reset_command(const std::string& schema, const std::string& key);

// Quotes of a string, type annotations and spaces of a list aside
_nodiscard bool same_value(std::string_view current, std::string_view wanted);
_nodiscard std::string quoted(std::string_view text);   // as a GVariant string
_nodiscard std::string unquoted(std::string_view value); // the value itself when it is not a string
_nodiscard std::vector<std::string> list_items(std::string_view value); // the strings of "['a', 'b']"
_nodiscard std::string list_value(const std::vector<std::string>& items);

} // namespace end
#endif /* XDUMP_GSETTINGS_H */
