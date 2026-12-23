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
##  @file Pam.hpp

File Description:
##  Lines of authentication added to the PAM services
\**************************************************************/
#ifndef XDUMP_PAM_H
    #define XDUMP_PAM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IAction.hpp"      // xdump::action::IAction
    #include <string_view>      // std::string_view
    #include <string>           // std::string

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class Pam final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "pam";};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The line of the entry, as written in the file of the service
_nodiscard std::string pam_line(const xdump::profile::PamEntry& entry);

} // namespace end
#endif /* XDUMP_PAM_H */
