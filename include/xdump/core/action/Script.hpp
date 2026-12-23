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
##  @file Script.hpp

File Description:
##  apply.sh, revert.sh and status.sh of a module: what TOML can't say
\**************************************************************/
#ifndef XDUMP_SCRIPT_H
    #define XDUMP_SCRIPT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IAction.hpp"      // xdump::action::IAction
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class Script final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "script";};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// bash <module>/<script>, with XDUMP_PROFILE, XDUMP_MODULE and XDUMP_FAMILY
_nodiscard std::vector<std::string> script_command(const xdump::plan::Context& context, const xdump::profile::Module& module, std::string_view script);

} // namespace end
#endif /* XDUMP_SCRIPT_H */
