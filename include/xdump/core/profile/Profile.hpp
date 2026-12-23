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
##  @file Profile.hpp

File Description:
##  Profile: xdump.toml and its modules, in the order they are applied
\**************************************************************/
#ifndef XDUMP_PROFILE_H
    #define XDUMP_PROFILE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Module.hpp"       // xdump::profile::Module
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xdump::profile { // namespace start
//----------------------------------------------------------------//
/* CLASS */

/*
 * <folder>/xdump.toml              name, description, modules (their order), [names], [when.<module>]
 * <folder>/modules/<name>/         module.toml, apply.sh, revert.sh, status.sh
 * <folder>/files/                  the dotfiles
*/
class Profile {
    private:
        std::filesystem::path _folder;
        std::string _name;
        std::string _description;
        std::vector<xdump::profile::Module> _modules; // order of application: the needed ones first

    public:
        // ---------- Pre-Function -------- //
        void load(const std::filesystem::path& folder); // throws Read (no profile there) and Parser
        _nodiscard const xdump::profile::Module* find(std::string_view name) const; // nullptr: no such module

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& folder(void) const                {return this->_folder;};
        _nodiscard inline const std::string& name(void) const                            {return this->_name;};
        _nodiscard inline const std::string& description(void) const                     {return this->_description;};
        _nodiscard inline const std::vector<xdump::profile::Module>& modules(void) const {return this->_modules;};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The modules sorted so every needed one comes before, the given order kept otherwise.
// Throws Parser: unknown module needed, or a cycle
_nodiscard std::vector<xdump::profile::Module> sort_modules(std::vector<xdump::profile::Module> modules);

} // namespace end
#endif /* XDUMP_PROFILE_H */
