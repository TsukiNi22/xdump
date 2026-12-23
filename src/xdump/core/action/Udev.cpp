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

// The rules are files of the module (see Files): nothing of their own to check
void xdump::action::Udev::check(const xdump::plan::Context& /* context */, const xdump::profile::Module& /* module */, xdump::action::Tally& /* tally */) const
{
    /* Nothing */
}

void xdump::action::Udev::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    const std::string folder = (context.systemRoot / "etc/udev/rules.d/").string();
    const auto first = std::find_if(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        if (step.module != module.name || !step.record.is_object() || step.record.value("kind", "") != "file") return false;
        return step.record.value("target", "").starts_with(folder);
    });

    if (first == plan.steps.end()) return;

    // Recorded before the files: the revert, last first, reloads once they are put back
    xdump::plan::Step remember;

    remember.module = module.name;
    remember.title = "remember to reload udev after a revert";
    remember.operation = xdump::plan::Operation::Forget;
    remember.record = {{"kind", "udev"}};
    (void)plan.steps.insert(first, std::move(remember));
    plan.steps.push_back(reload(module.name));
}

void xdump::action::Udev::revert(const xdump::plan::Context& /* context */, const xdump::profile::Module& module, const x::app::Value& /* record */,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    xdump::plan::Step step = reload(module.name);

    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Udev);
}
