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
##  @file Script.cpp

File Description:
##  apply.sh, revert.sh and status.sh of a module. status.sh: 0 set, 1 not, 2 partly
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Script.hpp"
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <optional>

enum class Answer {Set, Partly, Absent, Unknown};

// What is known without planning: status.sh when the profile is approved, else the journal
static Answer answer(const xdump::plan::Context& context, const xdump::profile::Module& module)
{
    if (module.statusScript) {
        if (!context.trusted) return Answer::Unknown; // a script of the profile is never run before the approval
        switch (context.host.query(xdump::action::script_command(context, module, "status.sh")).code) {
            case 0: return Answer::Set;
            case 1: return Answer::Absent;
            case 2: return Answer::Partly;
            default: return Answer::Unknown;
        }
    }
    for (const x::app::Value& record: context.journal.records(module.name))
        if (record.value("kind", "") == "script") return Answer::Set;
    return Answer::Unknown;
}

std::vector<std::string> xdump::action::script_command(const xdump::plan::Context& context, const xdump::profile::Module& module, std::string_view script)
{
    return {
        "env",
        "XDUMP_PROFILE=" + context.profile.folder().string(),
        "XDUMP_MODULE=" + module.folder.string(),
        "XDUMP_FAMILY=" + std::string(context.family.name()),
        "bash",
        (module.folder / script).string(),
    };
}

void xdump::action::Script::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (!module.applyScript && !module.statusScript) return;

    switch (answer(context, module)) {
        case Answer::Set:     ++tally.total; ++tally.set; break;
        case Answer::Absent:  ++tally.total; break;
        case Answer::Partly:  tally.total += 2; ++tally.set; break;
        case Answer::Unknown: tally.unknown = true; break;
    }
}

void xdump::action::Script::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (!module.applyScript) return;

    const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(),
        [](const x::app::Value&) {return true;});
    // A run which failed is run again, whatever status.sh says
    const bool unfinished = std::any_of(mine.begin(), mine.end(), [](const x::app::Value& record) {
        return record.value("unfinished", false);
    });

    if (answer(context, module) == Answer::Set && !unfinished) return;

    xdump::plan::Step step;
    step.module = module.name;
    step.title = "run apply.sh";
    step.command = xdump::action::script_command(context, module, "apply.sh");
    step.root = module.rootScript;
    // Recorded before it runs: a script failing halfway has to be reverted too
    if (mine.empty()) {
        step.record = {{"kind", "script"}, {"unfinished", true}};
        step.recordedFirst = true;
    }
    step.completes = {{"kind", "script"}};
    if (!module.revertScript) step.note = "no revert.sh: what this script does stays";
    plan.steps.push_back(std::move(step));
}

void xdump::action::Script::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& /* record */,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const bool planned = std::any_of(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        return step.module == module.name && step.title == "run revert.sh";
    });

    if (!module.revertScript) {
        plan.notices.push_back(module.name + ": no revert.sh, what apply.sh did stays");
        xdump::action::forget_record(module, "nothing undoes apply.sh", index, plan);
        return;
    }
    if (planned) {xdump::action::forget_record(module, "undone by the same revert.sh", index, plan); return;}

    xdump::plan::Step step;
    step.module = module.name;
    step.title = "run revert.sh";
    step.command = xdump::action::script_command(context, module, "revert.sh");
    step.root = module.rootScript;
    step.completes = {{"kind", "script"}};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
