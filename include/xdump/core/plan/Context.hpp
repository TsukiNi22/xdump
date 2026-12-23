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
##  @file Context.hpp

File Description:
##  What the actions need to know about the system and the profile
\**************************************************************/
#ifndef XDUMP_CONTEXT_H
    #define XDUMP_CONTEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../platform/IFamily.hpp"   // xdump::platform::IFamily, PackageSet
    #include "../profile/Profile.hpp"       // xdump::profile::Profile
    #include "../safety/validate.hpp"       // xdump::safety::is_under
    #include "../host/IHost.hpp"            // xdump::host::IHost
    #include "Journal.hpp"                  // xdump::plan::Journal
    #include <string_view>                  // std::string_view
    #include <filesystem>                   // std::filesystem::path
    #include <optional>                     // std::optional
    #include <string>                       // std::string
    #include <map>                          // std::map
    #include <set>                          // std::set

namespace xdump::plan { // namespace start
//----------------------------------------------------------------//
/* TYPEDEF */

using Owners = std::map<std::string, std::string>; // <what, module staying applied that needs it>

//----------------------------------------------------------------//
/* CLASS */

// What is installed and enabled, asked once and kept until something changes
class Inventory {
    private:
        std::optional<xdump::platform::PackageSet> _packages;
        std::optional<xdump::platform::PackageSet> _flatpaks;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard const xdump::platform::PackageSet& packages(xdump::host::IHost& host, const xdump::platform::IFamily& family);
        _nodiscard const xdump::platform::PackageSet& flatpaks(xdump::host::IHost& host);

        // ------------ Function ---------- //
        inline void clear(void) {this->_packages.reset(); this->_flatpaks.reset();};
};

//----------------------------------------------------------------//
/* STRUCT */

struct Context {
    const xdump::profile::Profile& profile;
    const xdump::platform::IFamily& family;
    xdump::host::IHost& host;
    xdump::plan::Inventory& inventory;
    const xdump::plan::Journal& journal;
    std::filesystem::path state;            // journal, backups, approved digests
    std::filesystem::path home;             // of the user
    std::filesystem::path systemRoot = "/"; // of the system files, a folder in the tests
    std::string desktop;                    // "gnome", "kde"..., lower case
    std::string run;                        // id of this run: its backups
    bool trusted = false;                   // the profile is approved: its scripts may run to tell its state
    Owners keptPackages;                    // packages a revert leaves to a module staying applied
    Owners keptFlatpaks;                    // same for the flatpaks
    std::set<std::string> reverting;        // modules this revert undoes
    std::set<std::string> reverted;         // the ones of them already undone by its earlier steps
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Where the target of a file entry is: ~ is the home, the other absolute paths go under systemRoot
_nodiscard std::filesystem::path target_path(const xdump::plan::Context& context, std::string_view target);

// Outside the home: written as root
_nodiscard inline bool needs_root_path(const xdump::plan::Context& context, const std::filesystem::path& target) {return !xdump::safety::is_under(target.parent_path(), context.home);};

// Desktop of XDG_CURRENT_DESKTOP ("ubuntu:GNOME" -> "gnome")
_nodiscard std::string desktop_name(std::string_view current);

} // namespace end
#endif /* XDUMP_CONTEXT_H */
