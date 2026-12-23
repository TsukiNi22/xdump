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
##  @file Trust.hpp

File Description:
##  A profile runs code: its approved content is remembered by a digest
\**************************************************************/
#ifndef XDUMP_TRUST_H
    #define XDUMP_TRUST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace xdump::safety { // namespace start
//----------------------------------------------------------------//
/* CLASS */

/*
 * <file>: {"approved": {"<profile folder>": "<digest>"}}. Any change of a file of the profile
 * changes the digest: the profile must be approved again
*/
class TrustStore {
    private:
        std::filesystem::path _file;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool approved(const std::filesystem::path& profile) const; // false too when the file is unreadable
        void approve(const std::filesystem::path& profile, const std::string& digest); // throws Write and Parser
        void forget(const std::filesystem::path& profile);

        // ---------- Constructor --------- //
        explicit TrustStore(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// SHA-256 (hexadecimal) of the names and contents of every file of the folder, .git apart. Throws Read
_nodiscard std::string profile_digest(const std::filesystem::path& folder);

} // namespace end
#endif /* XDUMP_TRUST_H */
