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
##  @file Request.hpp

File Description:
##  Command line of xdump: its flags, its command and the words after it
\**************************************************************/
#ifndef XDUMP_REQUEST_H
    #define XDUMP_REQUEST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>              // _nodiscard, utils::arguments::ArgParser
    #include <x/app/cli/completion.hpp>     // x::app::Completion
    #include <x/app/cli/common.hpp>         // x::app::Common
    #include <string_view>                  // std::string_view
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <map>                          // std::map

namespace xdump::cli { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Request {
    std::string command;            // empty: the menu
    std::vector<std::string> words; // after the command
    std::map<std::string, std::string> flags; // long name -> value, "" without one
    x::app::Common common;

    _nodiscard inline bool has(const std::string& flag) const {return this->flags.contains(flag);};
    _nodiscard std::string value(const std::string& flag) const; // "": not given
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_cold void set_flags(utils::arguments::ArgParser& parser);

/*
 * The words that are not flags nor their values are the command and its words, the rest goes to the
 * parser. Throws what the parser throws: unknown flag, -h (NoneException)
*/
_nodiscard xdump::cli::Request read_request(const utils::arguments::ArgParser& parser, const std::vector<std::string>& argv);

_nodiscard bool known_command(std::string_view command);

_nodiscard std::string help_text(void); // the commands, for the description of --help

_nodiscard x::app::Completion completion_words(void);

} // namespace end
#endif /* XDUMP_REQUEST_H */
