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
##  @file secrets.hpp

File Description:
##  Secret filters of a profile
\**************************************************************/
#ifndef XDUMP_SECRETS_H
    #define XDUMP_SECRETS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Finding {
    std::string file;      // relative to the folder
    std::size_t line = 0;  // 0: the file as a whole
    std::string what;
    bool blocking = true;  // false: only worth a look (an e-mail address)
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Why a file of this path is taken for a secret, empty: it isn't
_nodiscard std::string secret_path(const std::filesystem::path& relative);

// Keys, tokens, passwords and e-mail addresses of a text, `file` given to the findings. Nothing for a binary
_nodiscard std::vector<xdump::safety::Finding> scan_text(std::string_view content, const std::string& file);

// Paths and contents of every file of the folder, ".git" left out. Throws Read
_nodiscard std::vector<xdump::safety::Finding> scan_folder(const std::filesystem::path& folder);

_nodiscard bool blocks(const std::vector<xdump::safety::Finding>& findings); // one of them is blocking

//----------------------------------------------------------------//
/* FUNCTION */

// "files/env:3: a password or key"
_nodiscard inline std::string finding_line(const xdump::safety::Finding& finding)
{
    return finding.file + (finding.line == 0 ? std::string() : ":" + std::to_string(finding.line)) + ": " + finding.what;
}

} // namespace end
#endif /* XDUMP_SECRETS_H */
