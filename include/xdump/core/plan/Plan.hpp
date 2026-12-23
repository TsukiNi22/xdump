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
##  @file Plan.hpp

File Description:
##  Plan: every step of an apply or of a revert, known before anything is changed
\**************************************************************/
#ifndef XDUMP_PLAN_H
    #define XDUMP_PLAN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../safety/risk.hpp"        // xdump::safety::Risk
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <functional>                // std::function
    #include <filesystem>                // std::filesystem::path
    #include <optional>                  // std::optional
    #include <cstddef>                   // std::size_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <set>                       // std::set

namespace xdump::host { // namespace start
class IHost;
} // namespace end

namespace xdump::plan { // namespace start
//----------------------------------------------------------------//
/* ENUM */

enum class Operation {
    Run,    // a command
    Copy,   // source over target
    Link,   // target becomes a link to source
    Remove, // target
    Forget, // nothing: only takes a record out of the journal
};

//----------------------------------------------------------------//
/* STRUCT */

class Journal;

struct Step {
    std::string module;
    std::string title; // shown to the user
    xdump::plan::Operation operation = xdump::plan::Operation::Run;
    std::vector<std::string> command; // Run
    std::filesystem::path source;     // Copy, Link
    std::filesystem::path target;     // Copy, Link, Remove
    std::optional<std::string> staged; // written to `source` before the step
    bool root = false;
    std::string note;   // what a revert won't undo
    std::string detail; // difference of a file
    x::app::Value record;                // added to the journal once done, null: nothing
    bool recordedFirst = false;          // the record is added before the step: a failure may leave it half done
    x::app::Value completes;             // the records of the module like this one are unfinished until the step succeeds
    std::optional<std::size_t> consumes; // record of the journal removed once done (revert)
    // Called just before the step, to make what it writes from what is really there. false: what it changes is gone
    std::function<bool(xdump::plan::Step&, const xdump::plan::Journal&, xdump::host::IHost&)> prepare;
};

struct Plan {
    bool revert = false;
    std::vector<xdump::plan::Step> steps;
    std::vector<std::string> notices; // what is skipped, and why
    std::set<xdump::safety::Risk> risks;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool needs_root(const xdump::plan::Plan& plan);

// The command line of a step, or what it does with files
_nodiscard std::string shown_step(const xdump::plan::Step& step);

// Every step, one line each, with its notes; differences of files when `details`
_nodiscard std::string shown_plan(const xdump::plan::Plan& plan, const bool details = true);

} // namespace end
#endif /* XDUMP_PLAN_H */
