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
##  @file Plymouth.cpp

File Description:
##  Theme of the boot screen
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Plymouth.hpp"
#include <optional>
#include <utility>
#include <string>
#include <vector>

// The full path: /usr/sbin is not in the PATH of a user everywhere
static const std::string Tool = "/usr/sbin/plymouth-set-default-theme";

static std::optional<std::string> current_theme(const xdump::plan::Context& context)
{
    const x::app::CommandResult result = context.host.query({Tool});

    if (result.code != 0) return std::nullopt;

    const std::vector<std::string> lines = xdump::platform::split_lines(result.output);

    if (lines.empty()) return std::nullopt;
    return lines.front();
}

static xdump::plan::Step theme_step(const std::string& module, const std::string& theme)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = "set the boot screen theme " + theme;
    step.command = {Tool, "-R", theme};
    step.root = true;
    return step;
}

void xdump::action::Plymouth::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (module.plymouth.empty()) return;

    const std::optional<std::string> theme = current_theme(context);

    ++tally.total;
    if (!theme.has_value()) tally.unknown = true;
    else if (*theme == module.plymouth) ++tally.set;
}

void xdump::action::Plymouth::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.plymouth.empty()) return;

    const std::optional<std::string> theme = current_theme(context);

    if (!theme.has_value()) {
        plan.notices.push_back(module.name + ": plymouth not found, its theme is skipped (apply again once installed)");
        return;
    }
    if (*theme == module.plymouth) return;

    xdump::plan::Step step = theme_step(module.name, module.plymouth);

    step.record = {{"kind", "plymouth"}, {"previous", *theme}, {"written", module.plymouth}};
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}

void xdump::action::Plymouth::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string previous = record.value("previous", "");
    const std::optional<std::string> theme = current_theme(context);

    if (previous.empty() || (theme.has_value() && *theme != previous && *theme != record.value("written", ""))) {
        xdump::action::forget_record(module, "boot screen theme changed since the apply, left as it is", index, plan);
        return;
    }

    xdump::plan::Step step = theme_step(module.name, previous);

    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}
