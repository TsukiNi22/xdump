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
##  @file commands.cpp

File Description:
##  Commands of the command line: each prints what it does and returns the exit code
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/commands.hpp"
#include <x/app/settings/access.hpp>
#include <algorithm>
#include <string>
#include <vector>

bool xdump::cli::ask_yes(xdump::cli::Io& io, std::string_view question)
{
    std::string answer;

    if (!io.interactive) return false;
    io.out << question << " [y/N] " << std::flush;
    if (!std::getline(io.in, answer)) return false;
    return answer == "y" || answer == "Y" || answer == "yes";
}

// "boot, optional"
static std::string marks(const xdump::plan::ModuleStatus& status)
{
    std::string text;

    for (const xdump::safety::Risk risk: status.risks)
        text += (text.empty() ? "" : ", ") + xdump::safety::risk_name(risk);
    if (status.optional) text += text.empty() ? "optional" : ", optional";
    return text;
}

static std::string padded(const std::string& text, const std::size_t width)
{
    return text.size() < width ? text + std::string(width - text.size(), ' ') : text + " ";
}

int xdump::cli::show_status(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    const std::vector<xdump::plan::ModuleStatus> modules = workspace.engine().status();
    std::size_t width = 8;

    if (request.common.json) {
        x::app::Value list = x::app::Value::array();
        for (const xdump::plan::ModuleStatus& status: modules) {
            x::app::Value risks = x::app::Value::array();
            for (const xdump::safety::Risk risk: status.risks)
                risks.push_back(xdump::safety::risk_name(risk));
            list.push_back({{"name", status.name}, {"title", status.title}, {"category", status.category},
                {"state", xdump::plan::state_name(status.state)}, {"applied", status.applied}, {"optional", status.optional}, {"risks", risks}});
        }
        io.out << x::app::Value({{"profile", workspace.profile().name()}, {"trusted", workspace.engine().trusted()}, {"modules", list}}).dump(2) << std::endl;
        return OK;
    }

    for (const xdump::plan::ModuleStatus& status: modules)
        width = std::max(width, status.name.size() + 2);
    io.out << workspace.profile().name() << (workspace.engine().trusted() ? "" : " (not approved: `xdump trust`)") << std::endl;
    for (const xdump::plan::ModuleStatus& status: modules) {
        io.out << "  " << padded(status.name, width) << padded(xdump::plan::state_name(status.state), 9)
            << padded(status.applied ? "applied" : "", 9) << marks(status) << std::endl;
    }
    return OK;
}

int xdump::cli::show_plan(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    const xdump::plan::Plan plan = workspace.engine().apply(request.words);

    io.out << xdump::plan::shown_plan(plan, request.has("details"));
    return OK;
}

// The scripts and root actions, then the approval. `accepted`: asked by `trust --yes`, never by apply --yes.
// False: not approved
static bool approve(xdump::workspace::Workspace& workspace, const bool accepted, xdump::cli::Io& io)
{
    io.out << "The profile " << workspace.profile().folder().string() << " runs:" << std::endl;
    for (const std::string& line: workspace.engine().review())
        io.out << "  " << line << std::endl;
    io.out << "A profile can run anything: approve it like you would a program." << std::endl;
    if (!accepted && !xdump::cli::ask_yes(io, "approve this profile?")) {
        io.err << "profile not approved" << (io.interactive ? "" : ": run `xdump trust` first") << std::endl;
        return false;
    }
    workspace.engine().approve();
    return true;
}

int xdump::cli::approve_profile(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (workspace.engine().trusted()) {
        io.out << "already approved" << std::endl;
        return OK;
    }
    return approve(workspace, request.has("yes"), io) ? OK : KO;
}

// The confirmations of a plan shown to the user, then its run
static int confirm_and_run(xdump::workspace::Workspace& workspace, const xdump::plan::Plan& plan, const xdump::cli::Request& request,
    xdump::cli::Io& io)
{
    std::string confirmation = request.value("confirm");

    if (plan.steps.empty()) return OK;
    if (!plan.risks.empty()) {
        // --yes never stands for the typed confirmation of a risky change
        if (confirmation.empty() && io.interactive) {
            io.out << "type the name of this computer (" << workspace.system().host << ") to go on: " << std::flush;
            (void)std::getline(io.in, confirmation);
        }
        if (confirmation != workspace.system().host) {
            io.err << "not confirmed: nothing done" << (io.interactive ? "" : " (give --confirm <name of this computer>)") << std::endl;
            return KO;
        }
    } else if (!request.has("yes") && !xdump::cli::ask_yes(io, plan.revert ? "revert?" : "apply?")) {
        io.err << "nothing done" << (io.interactive ? "" : " (give --yes)") << std::endl;
        return KO;
    }

    const xdump::plan::Report report = workspace.run(plan, confirmation, [&io](std::string_view line) {io.out << line << std::endl;});

    for (const std::string& error: report.errors)
        io.err << "error: " << error << std::endl;
    io.out << report.done << " done, " << report.failed << " failed, " << report.skipped << " skipped" << std::endl;
    if (report.refused) io.err << "the password was not given: stopped there" << std::endl;
    return report.ok() ? OK : KO;
}

int xdump::cli::apply_modules(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (!workspace.engine().trusted() && !approve(workspace, false, io)) return KO;

    const xdump::plan::Plan plan = workspace.engine().apply(request.words);

    io.out << xdump::plan::shown_plan(plan, request.has("details"));
    return confirm_and_run(workspace, plan, request, io);
}

int xdump::cli::revert_modules(xdump::workspace::Workspace& workspace, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (!workspace.engine().trusted() && !approve(workspace, false, io)) return KO;

    const xdump::plan::Plan plan = workspace.engine().revert(request.words);

    io.out << xdump::plan::shown_plan(plan, request.has("details"));
    return confirm_and_run(workspace, plan, request, io);
}
