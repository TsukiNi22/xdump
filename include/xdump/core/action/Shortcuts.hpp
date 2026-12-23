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
##  @file Shortcuts.hpp

File Description:
##  Custom keyboard shortcuts of GNOME
\**************************************************************/

#ifndef XDUMP_SHORTCUTS_H
    #define XDUMP_SHORTCUTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../safety/validate.hpp" // xdump::safety::slug
    #include "IAction.hpp"            // xdump::action::IAction
    #include <string_view>            // std::string_view
    #include <cstddef>                // std::size_t
    #include <string>                 // std::string

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* DEFINE */

// The paths of the custom shortcuts, and the schema of one of them
inline constexpr const char* SHORTCUTS_SCHEMA = "org.gnome.settings-daemon.plugins.media-keys";
inline constexpr const char* SHORTCUTS_KEY = "custom-keybindings";
inline constexpr const char* SHORTCUT_SCHEMA = "org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:";

//----------------------------------------------------------------//
/* PROTOTYPE */

// The path xdump gives to the shortcut of a name
_nodiscard inline std::string shortcut_path(std::string_view name) {return "/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings/xdump-" + xdump::safety::slug(name) + "/";};

//----------------------------------------------------------------//
/* CLASS */

class Shortcuts final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "shortcut";};
};

} // namespace end
#endif /* XDUMP_SHORTCUTS_H */
