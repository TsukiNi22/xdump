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
##  @file IAction.hpp

File Description:
##  One kind of change a module asks for: its state, its plan and its revert
\**************************************************************/
#ifndef XDUMP_IACTION_H
    #define XDUMP_IACTION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../profile/Module.hpp"     // xdump::profile::Module
    #include "../plan/Context.hpp"       // xdump::plan::Context
    #include "../plan/Plan.hpp"          // xdump::plan::Plan
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <cstddef>                   // std::size_t
    #include <string>                    // std::string
    #include <memory>                    // std::unique_ptr
    #include <vector>                    // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

// How much of what a module asks for is already there
struct Tally {
    std::size_t set = 0;
    std::size_t total = 0;
    bool unknown = false; // something can't be told
};

//----------------------------------------------------------------//
/* CLASS */

class IAction {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::string_view kind(void) const = 0; // of its journal records
        virtual void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const = 0;
        virtual void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const = 0;
        // Steps undoing the record; the last one takes it out of the journal (Step::consumes)
        virtual void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const = 0;

        // ----------- Destructor --------- //
        virtual ~IAction() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::vector<std::unique_ptr<xdump::action::IAction>> make_actions(void); // in the order of application

// A step that only takes the record out of the journal
void forget_record(const xdump::profile::Module& module, std::string_view title, const std::size_t index, xdump::plan::Plan& plan);

// A step giving a record to a module staying applied, which reverts `what` in its turn
void hand_over(const std::string& owner, const x::app::Value& record, std::string_view what, xdump::plan::Plan& plan);

} // namespace end
#endif /* XDUMP_IACTION_H */
