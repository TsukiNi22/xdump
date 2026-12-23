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
##  @file Runner.hpp

File Description:
##  Runs a plan, once the profile is approved and the risky changes confirmed
\**************************************************************/
#ifndef XDUMP_RUNNER_H
    #define XDUMP_RUNNER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "../host/IHost.hpp"             // xdump::host::IHost
    #include "Journal.hpp"                   // xdump::plan::Journal
    #include "Plan.hpp"                      // xdump::plan::Plan
    #include <x/app/privilege/Privilege.hpp> // x::app::OutputLine
    #include <filesystem>                    // std::filesystem::path
    #include <cstddef>                       // std::size_t
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xdump::plan { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

// What the user agreed to
struct Gate {
    bool trusted = false;     // the profile is approved as it is now
    std::string confirmation; // typed by the user
    std::string expected;     // what must be typed for a risky plan: the name of the computer
};

struct Report {
    std::size_t done = 0;
    std::size_t failed = 0;
    std::size_t skipped = 0;
    bool refused = false; // the password of root was not given: stopped there
    std::vector<std::string> errors;

    _nodiscard inline bool ok(void) const {return this->failed == 0 && !this->refused;};
};

//----------------------------------------------------------------//
/* CLASS */

class Runner {
    private:
        xdump::host::IHost& _host;
        xdump::plan::Journal& _journal;
        std::filesystem::path _state;

        // ---------- Pre-Function -------- //
        _nodiscard bool execute_(const xdump::plan::Step& step, const x::app::OutputLine& line, xdump::plan::Report& report) const;

    public:
        // ---------- Pre-Function -------- //
        // A failure stops its module, the others go on. Throws UnauthorizedCall: not approved or not confirmed
        _nodiscard xdump::plan::Report run(const xdump::plan::Plan& plan, const xdump::plan::Gate& gate, const x::app::OutputLine& line);

        // ---------- Constructor --------- //
        Runner(xdump::host::IHost& host, xdump::plan::Journal& journal, std::filesystem::path state)
        : _host{host}, _journal{journal}, _state{std::move(state)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Throws UnauthorizedCall when the gate doesn't let the plan run
void check_gate(const xdump::plan::Plan& plan, const xdump::plan::Gate& gate);

} // namespace end
#endif /* XDUMP_RUNNER_H */
