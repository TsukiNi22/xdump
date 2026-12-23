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
##  @file edit.hpp

File Description:
##  Backup and rewrite of the system files a module edits
\**************************************************************/
#ifndef XDUMP_EDIT_H
    #define XDUMP_EDIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../plan/Context.hpp"  // xdump::plan::Context
    #include "../plan/Plan.hpp"     // xdump::plan::Plan, Step
    #include <string_view>          // std::string_view
    #include <filesystem>           // std::filesystem::path
    #include <optional>             // std::optional
    #include <string>               // std::string
    #include <vector>               // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Where what was at `file` is kept: in the state folder, under /var/lib/xdump for a system file
_nodiscard std::filesystem::path backup_path(const xdump::plan::Context& context, const std::string& module,
    const std::filesystem::path& file, const bool root);

// Copy of what is at `file` into `backup`, as root when the file is a system one
void backup_steps(const std::string& module, const std::filesystem::path& file, const std::filesystem::path& backup,
    const bool root, xdump::plan::Plan& plan);

// Text of the file as the steps of the plan leave it. nullopt: no plain file to edit
_nodiscard std::optional<std::string> planned_text(const xdump::plan::Plan& plan, const std::filesystem::path& file);

// Backup of `file`, then `text` written in it. The writing step is returned, the last of the plan
_nodiscard xdump::plan::Step& rewrite_file(const xdump::plan::Context& context, const std::string& module,
    const std::filesystem::path& file, const std::string& text, xdump::plan::Plan& plan);

// Every line, the empty ones too
_nodiscard std::vector<std::string> text_lines(std::string_view text);

// The lines, each one ended
_nodiscard std::string joined_lines(const std::vector<std::string>& lines);

} // namespace end
#endif /* XDUMP_EDIT_H */
