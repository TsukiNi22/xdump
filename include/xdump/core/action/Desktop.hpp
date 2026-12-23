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
##  @file Desktop.hpp

File Description:
##  Theme and settings of the desktop
\**************************************************************/

#ifndef XDUMP_DESKTOP_H
    #define XDUMP_DESKTOP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "IAction.hpp"     // xdump::action::IAction
    #include <string_view>     // std::string_view
    #include <cstddef>         // std::size_t
    #include <vector>          // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// The [theme] then the [[settings]] of a module, all as settings
_nodiscard std::vector<xdump::profile::SettingEntry> module_settings(const xdump::profile::Module& module);

//----------------------------------------------------------------//
/* CLASS */

class Desktop final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "setting";};
};

} // namespace end
#endif /* XDUMP_DESKTOP_H */
