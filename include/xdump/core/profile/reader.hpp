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
##  @file reader.hpp

File Description:
##  Reading of module.toml and of the values of a TOML file, with errors that name the key
\**************************************************************/
#ifndef XDUMP_PROFILE_READER_H
    #define XDUMP_PROFILE_READER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "Module.hpp"                // xdump::profile::Module
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <map>                       // std::map

namespace xdump::profile { // namespace start
//----------------------------------------------------------------//
/* TYPEDEF */

using NameTable = std::map<std::string, std::map<std::string, std::string>>; // <common, <family, package>>

//----------------------------------------------------------------//
/* PROTOTYPE */

// `where` begins the message of the errors: "modules/shell/module.toml". Every function throws Parser
_nodiscard std::string read_string(const x::app::Value& table, std::string_view key, std::string_view where, std::string fallback = "");
_nodiscard bool read_bool(const x::app::Value& table, std::string_view key, std::string_view where, const bool fallback);
_nodiscard std::vector<std::string> read_list(const x::app::Value& table, std::string_view key, std::string_view where);
_nodiscard xdump::profile::NameTable read_names(const x::app::Value& table, std::string_view where);
_nodiscard xdump::profile::Condition read_condition(const x::app::Value& table, std::string_view where);

// Module of the folder modules/<name>, with its scripts
_nodiscard xdump::profile::Module read_module(const std::filesystem::path& folder);

} // namespace end
#endif /* XDUMP_PROFILE_READER_H */
