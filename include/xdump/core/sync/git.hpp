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
##  @file git.hpp

File Description:
##  Git sync: the profile as a repository, secrets looked for before anything is committed or pushed
\**************************************************************/
#ifndef XDUMP_GIT_H
    #define XDUMP_GIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "../safety/secrets.hpp"         // xdump::safety::Finding
    #include "../host/IHost.hpp"             // xdump::host::IHost
    #include <x/app/privilege/Privilege.hpp> // x::app::OutputLine
    #include <x/app/process/Command.hpp>     // x::app::CommandResult
    #include <filesystem>                    // std::filesystem::path
    #include <cstddef>                       // std::size_t
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xdump::sync { // namespace start
//----------------------------------------------------------------//
/* ENUM */

enum class Visibility {
    Public,
    Private,
    Unknown,
};

//----------------------------------------------------------------//
/* STRUCT */

struct Committed {
    bool done = false;                            // false: nothing to commit, or a blocking finding
    std::vector<xdump::safety::Finding> findings; // in the files that changed
};

// What a push would send
struct Outgoing {
    std::string remote;
    std::size_t commits = 0;
    std::vector<xdump::safety::Finding> findings; // in every commit not yet on the remote
    xdump::sync::Visibility visibility = xdump::sync::Visibility::Unknown;
};

//----------------------------------------------------------------//
/* CLASS */

// git is run with hooks, file system monitor and "ext::" remotes off. Every function throws
// InvalidAction when git fails, with what it said
class GitSync {
    private:
        xdump::host::IHost& _host;
        std::filesystem::path _folder;

        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> command_(const std::vector<std::string>& words) const;
        _nodiscard std::string output_(const std::vector<std::string>& words) const; // throws InvalidAction
        _nodiscard bool hasUpstream_(void) const;
        void checkRepository_(void) const; // throws InvalidAction

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool repository(void) const; // the folder itself, not one above
        _nodiscard std::string remote(void) const; // "origin", empty: none
        void setRemote(const std::string& url);    // the repository is made when needed. Throws InvalidArgument
        _nodiscard std::vector<std::string> pending(void) const; // files changed and not committed
        _nodiscard xdump::sync::Committed commit(const std::string& message); // everything, unless a secret
        _nodiscard xdump::sync::Outgoing outgoing(void) const; // throws InvalidAction without a remote
        _nodiscard x::app::CommandResult push(const x::app::OutputLine& line);
        _nodiscard x::app::CommandResult pull(const x::app::OutputLine& line); // fast forward only

        // ---------- Constructor --------- //
        GitSync(xdump::host::IHost& host, std::filesystem::path folder): _host{host}, _folder{std::move(folder)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::string sync_message(void); // "sync: <date>"

// Asked to `gh` for a repository of github.com, else unknown
_nodiscard xdump::sync::Visibility remote_visibility(xdump::host::IHost& host, const std::string& url);

} // namespace end
#endif /* XDUMP_GIT_H */
