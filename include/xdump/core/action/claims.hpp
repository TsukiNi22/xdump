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
##  @file claims.hpp

File Description:
##  Records of several modules about one thing: who owns it, what was there before, what stays
\**************************************************************/
#ifndef XDUMP_CLAIMS_H
    #define XDUMP_CLAIMS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../plan/Context.hpp"       // xdump::plan::Context
    #include "../plan/Plan.hpp"          // xdump::plan::Plan
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <functional>                // std::function
    #include <optional>                  // std::optional
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* TYPEDEF */

using Matches = std::function<bool(const x::app::Value&)>; // the record is about that thing

//----------------------------------------------------------------//
/* STRUCT */

// A record of another module about the same thing: applied, or asked earlier in the plan
struct Claim {
    std::string module;
    x::app::Value record;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The applied records of the module
_nodiscard std::vector<x::app::Value> own_claims(const xdump::plan::Context& context, std::string_view module,
    std::string_view kind, const xdump::action::Matches& same);

// The ones of the other modules: the journal first, then the steps of the plan
_nodiscard std::vector<xdump::action::Claim> other_claims(const xdump::plan::Context& context, const xdump::plan::Plan& plan,
    std::string_view module, std::string_view kind, const xdump::action::Matches& same);

// Without the modules already undone by this revert
_nodiscard std::vector<xdump::action::Claim> remaining(const xdump::plan::Context& context, std::vector<xdump::action::Claim> claims);

// The one of an owner this revert leaves applied, the last of them. nullptr: it undoes them all
_nodiscard const xdump::action::Claim* staying_claim(const xdump::plan::Context& context, const std::vector<xdump::action::Claim>& owners);

// The record of the first writer, the one keeping what was there before xdump. nullptr: nobody wrote it
_nodiscard const x::app::Value* first_claim(const std::vector<x::app::Value>& own, const std::vector<xdump::action::Claim>& others);

// Last word of the latest step of the plan running `command`, whatever its own last word
_nodiscard std::optional<std::string> planned_argument(const xdump::plan::Plan& plan, const std::vector<std::string>& command);

// One notice for each other module asking for another value
void note_conflict(const std::vector<xdump::action::Claim>& others, const std::string& module, std::string_view what,
    const xdump::action::Matches& differs, xdump::plan::Plan& plan);

} // namespace end
#endif /* XDUMP_CLAIMS_H */
