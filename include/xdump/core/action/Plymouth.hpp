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
##  @file Plymouth.hpp

File Description:
##  Theme of the boot screen
\**************************************************************/
#ifndef XDUMP_PLYMOUTH_H
    #define XDUMP_PLYMOUTH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IAction.hpp"      // xdump::action::IAction
    #include <string_view>      // std::string_view

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class Plymouth final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "plymouth";};
};

} // namespace end
#endif /* XDUMP_PLYMOUTH_H */
