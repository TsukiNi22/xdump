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
##  @file Workspace.hpp

File Description:
##  A loaded profile on a system: what every interface works with
\**************************************************************/
#ifndef XDUMP_WORKSPACE_H
    #define XDUMP_WORKSPACE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "../../platform/IFamily.hpp" // xdump::platform::IFamily
    #include "../profile/Profile.hpp"     // xdump::profile::Profile
    #include "../plan/Engine.hpp"         // xdump::plan::Engine
    #include "../plan/Runner.hpp"         // xdump::plan::Report
    #include "../host/IHost.hpp"          // xdump::host::IHost
    #include <x/app/doctor/Doctor.hpp>    // x::app::Doctor
    #include <filesystem>                 // std::filesystem::path
    #include <memory>                     // std::unique_ptr
    #include <string>                     // std::string

namespace xdump::workspace { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

// The computer the profile is applied to
struct System {
    std::string family;                     // "fedora", "debian", "arch"
    std::filesystem::path state;            // journals, backups, approved digests
    std::filesystem::path home;
    std::filesystem::path systemRoot = "/";
    std::string desktop;                    // "gnome"..., lower case
    std::string host;                       // typed to confirm a risky change
};

//----------------------------------------------------------------//
/* CLASS */

class Workspace {
    private:
        xdump::workspace::System _system;
        std::filesystem::path _folder; // of the profile
        xdump::profile::Profile _profile;
        std::unique_ptr<xdump::platform::IFamily> _family;
        xdump::host::IHost& _host;
        std::unique_ptr<xdump::plan::Engine> _engine;

    public:
        // ---------- Pre-Function -------- //
        void reload(void); // the profile read again. Throws Read, Parser
        // Throws UnauthorizedCall: profile not approved, or risky plan and `confirmation` is not the host name
        _nodiscard xdump::plan::Report run(const xdump::plan::Plan& plan, const std::string& confirmation, const x::app::OutputLine& line);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline xdump::plan::Engine& engine(void)                  {return *this->_engine;};
        _nodiscard inline const xdump::profile::Profile& profile(void) const {return this->_profile;};
        _nodiscard inline const xdump::workspace::System& system(void) const {return this->_system;};

        // ---------- Constructor --------- //
        Workspace(xdump::host::IHost& host, xdump::workspace::System system, std::filesystem::path folder); // throws Read, Parser
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard xdump::workspace::System this_system(void); // throws InvalidArgument: distribution not supported

// "distribution", "root actions", "flatpak" and "profile" (`folder`, empty: none chosen)
void add_checks(x::app::Doctor& doctor, const std::filesystem::path& folder);

} // namespace end
#endif /* XDUMP_WORKSPACE_H */
