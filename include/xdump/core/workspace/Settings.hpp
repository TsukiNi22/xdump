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
##  @file Settings.hpp

File Description:
##  Settings of xdump and the search of the profile
\**************************************************************/
#ifndef XDUMP_SETTINGS_H
    #define XDUMP_SETTINGS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/app/settings/Document.hpp>  // x::app::Document
    #include <string_view>                  // std::string_view
    #include <filesystem>                   // std::filesystem::path

namespace xdump::workspace { // namespace start
//----------------------------------------------------------------//
/* CLASS */

// <config>/settings.json
class Settings {
    private:
        x::app::Document _document;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::filesystem::path profile(void) const; // empty: none chosen
        void setProfile(const std::filesystem::path& folder); // saved at once. Throws Write
        // Folder a profile is kept the same as, empty: none (git, or no sync)
        _nodiscard std::filesystem::path syncFolder(const std::filesystem::path& profile) const;
        void setSyncFolder(const std::filesystem::path& profile, const std::filesystem::path& folder); // empty: forgotten. Saved at once

        void setOption(std::string_view key, const std::string& value); // saved at once. Throws Write

        // ------------ Function ---------- //
        /* option */
        _nodiscard inline std::string option(std::string_view key) const {return this->_document.get(key, "");}; // "theme", "language"; empty: the system one

        inline void load(void) {(void)this->_document.load();}; // no file: the defaults. Throws Parser

        // ---------- Constructor --------- //
        explicit Settings(const std::filesystem::path& file): _document{file} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The first given: `asked` (--profile), `environment` (XDUMP_PROFILE), the saved one, `current` when it
// holds a xdump.toml. Throws Read: none
_nodiscard std::filesystem::path find_profile(std::string_view asked, std::string_view environment,
    const xdump::workspace::Settings& settings, const std::filesystem::path& current);

} // namespace end
#endif /* XDUMP_SETTINGS_H */
