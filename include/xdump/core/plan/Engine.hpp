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
##  @file Engine.hpp

File Description:
##  State of the modules of a profile and the plans of their apply and revert
\**************************************************************/
#ifndef XDUMP_ENGINE_H
    #define XDUMP_ENGINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../action/IAction.hpp"    // xdump::action::IAction
    #include "../safety/Trust.hpp"      // xdump::safety::TrustStore
    #include "Context.hpp"              // xdump::plan::Context, Inventory
    #include "Journal.hpp"              // xdump::plan::Journal
    #include "Plan.hpp"                 // xdump::plan::Plan
    #include <filesystem>               // std::filesystem::path
    #include <memory>                   // std::unique_ptr
    #include <string>                   // std::string
    #include <vector>                   // std::vector
    #include <set>                      // std::set

namespace xdump::plan { // namespace start
//----------------------------------------------------------------//
/* ENUM */

enum class State {
    Set,
    Partly,
    Absent,
    Skipped, // not for this system
    Unknown, // a script that nothing can tell about
};

//----------------------------------------------------------------//
/* STRUCT */

struct ModuleStatus {
    std::string name;
    std::string title;
    std::string category;
    std::string description;
    xdump::plan::State state = xdump::plan::State::Unknown;
    bool applied = false;  // the journal has something to revert
    bool optional = false; // only applied when named
    std::set<xdump::safety::Risk> risks;
};

struct EngineSettings {
    std::filesystem::path state;            // journals, backups, approved digests
    std::filesystem::path home;
    std::filesystem::path systemRoot = "/"; // a folder in the tests
    std::string desktop;                    // "gnome"..., lower case
};

//----------------------------------------------------------------//
/* CLASS */

class Engine {
    private:
        const xdump::profile::Profile& _profile;
        const xdump::platform::IFamily& _family;
        xdump::host::IHost& _host;
        xdump::plan::EngineSettings _settings;
        xdump::plan::Journal _journal;
        xdump::plan::Inventory _inventory;
        xdump::safety::TrustStore _trust;
        std::vector<std::unique_ptr<xdump::action::IAction>> _actions;

        // ---------- Pre-Function -------- //
        _nodiscard xdump::plan::Context context_(const bool trusted);
        _nodiscard std::vector<const xdump::profile::Module*> selection_(const std::vector<std::string>& names, xdump::plan::Plan& plan) const;
        _nodiscard xdump::plan::State state_(const xdump::plan::Context& context, const xdump::profile::Module& module) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xdump::plan::ModuleStatus> status(void);
        // No name: every module of this system that is neither optional nor risky. Throws InvalidArgument: unknown name
        _nodiscard xdump::plan::Plan apply(const std::vector<std::string>& names);
        // No name: everything the journal has. Throws InvalidArgument: unknown name
        _nodiscard xdump::plan::Plan revert(const std::vector<std::string>& names);
        _nodiscard std::vector<std::string> review(void) const; // what approving the profile allows
        _nodiscard bool matches(const xdump::profile::Module& module) const; // its conditions, on this system
        void refresh(void); // forgets what is installed, reads the journal again

        // ------------ Function ---------- //
        inline void approve(void) {this->_trust.approve(this->_profile.folder(), xdump::safety::profile_digest(this->_profile.folder()));}; // as it is now. Throws Read, Write
        /* getter */
        _nodiscard inline bool trusted(void) const            {return this->_trust.approved(this->_profile.folder());};
        _nodiscard inline xdump::plan::Journal& journal(void) {return this->_journal;};
        _nodiscard inline const xdump::profile::Profile& profile(void) const      {return this->_profile;};
        _nodiscard inline const xdump::plan::EngineSettings& settings(void) const {return this->_settings;};

        // ---------- Constructor --------- //
        Engine(const xdump::profile::Profile& profile, const xdump::platform::IFamily& family, xdump::host::IHost& host,
            xdump::plan::EngineSettings settings); // throws Parser: broken journal
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::string state_name(const xdump::plan::State state); // "set", "partly", "absent", "skipped", "unknown"

// What the file targets (and, later, the other entries) of the module can break
_nodiscard std::set<xdump::safety::Risk> module_risks(const xdump::profile::Module& module);

} // namespace end
#endif /* XDUMP_ENGINE_H */
