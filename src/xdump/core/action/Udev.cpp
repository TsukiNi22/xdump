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
##  @file Udev.cpp

File Description:
##  Reload of the udev rules
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/claims.hpp"
#include "xdump/core/action/Udev.hpp"
#include <algorithm>
#include <utility>
#include <string>

static xdump::plan::Step reload(const std::string& module)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = "reload the udev rules";
    step.command = {"udevadm", "control", "--reload"};
    step.root = true;
    return step;
}

// The step writes a file of the folder
static bool writes_under(const xdump::plan::Step& step, const std::string& folder)
{
    if (step.operation == xdump::plan::Operation::Copy || step.operation == xdump::plan::Operation::Link)
        return step.target.string().starts_with(folder);
    return step.command.size() > 1 && step.command.front() == "install" && step.command.back().starts_with(folder);
}

// The rules are files of the module (see Files): nothing of their own to check
void xdump::action::Udev::check(const xdump::plan::Context& /* context */, const xdump::profile::Module& /* module */, xdump::action::Tally& /* tally */) const
{
    /* Nothing */
}

void xdump::action::Udev::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    const std::string folder = (context.systemRoot / "etc/udev/rules.d/").string();
    const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(),
        [](const x::app::Value&) {return true;});
    // A reload which failed is run again, even with no rule left to write
    const bool unfinished = std::any_of(mine.begin(), mine.end(), [](const x::app::Value& record) {
        return record.value("unfinished", false);
    });
    const auto first = std::find_if(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        return step.module == module.name && writes_under(step, folder);
    });
    const bool written = first != plan.steps.end();

    if (!written && !unfinished) return;

    // Recorded before the files: the revert, last first, reloads once they are put back
    if (written && mine.empty()) {
        xdump::plan::Step remember;

        remember.module = module.name;
        remember.title = "remember to reload udev after a revert";
        remember.operation = xdump::plan::Operation::Forget;
        remember.record = {{"kind", "udev"}, {"unfinished", true}};
        (void)plan.steps.insert(first, std::move(remember));
    }
    plan.steps.push_back(reload(module.name));
    plan.steps.back().completes = {{"kind", "udev"}};
}

void xdump::action::Udev::revert(const xdump::plan::Context& /* context */, const xdump::profile::Module& module, const x::app::Value& /* record */,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    xdump::plan::Step step = reload(module.name);

    step.completes = {{"kind", "udev"}};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Udev);
}
