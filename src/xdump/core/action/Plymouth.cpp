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
#include "xdump/core/action/claims.hpp"
#include <algorithm>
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

// Every record of the theme: there is one theme
static const xdump::action::Matches AnyTheme = [](const x::app::Value&) {return true;};

void xdump::action::Plymouth::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.plymouth.empty()) return;

    const std::optional<std::string> theme = current_theme(context);

    if (!theme.has_value()) {
        plan.notices.push_back(module.name + ": plymouth not found, its theme is skipped (apply again once installed)");
        return;
    }

    const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), AnyTheme);
    const std::vector<xdump::action::Claim> others =
        xdump::action::other_claims(context, plan, module.name, this->kind(), AnyTheme);
    xdump::action::note_conflict(others, module.name, "the boot screen theme", [&](const x::app::Value& other) {
        return other.value("written", "") != module.plymouth;
    }, plan);

    // The theme before xdump is kept once, by whoever set it first
    const x::app::Value* first = xdump::action::first_claim(mine, others);
    x::app::Value record = {{"kind", "plymouth"}, {"previous", first ? first->value("previous", "") : *theme},
        {"written", module.plymouth}};
    const bool unfinished = std::any_of(mine.begin(), mine.end(), [](const x::app::Value& old) {return old.value("unfinished", false);});
    // An earlier step of the plan may set another theme: this one is then set after it
    const std::string pending = xdump::action::planned_argument(plan, {Tool, "-R", ""}).value_or(module.plymouth);

    if (*theme == module.plymouth && pending == module.plymouth && !unfinished) {
        if (mine.empty() && !others.empty())
            xdump::action::hand_over(module.name, record, "the boot screen theme", plan);
        return;
    }

    xdump::plan::Step step = theme_step(module.name, module.plymouth);

    // Set then a failed rebuild of the initramfs is possible: the record is there before the step
    if (std::none_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {return old.value("written", "") == module.plymouth;})) {
        record["unfinished"] = true;
        step.record = std::move(record);
        step.recordedFirst = true;
    }
    step.completes = {{"kind", "plymouth"}};
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}

void xdump::action::Plymouth::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string previous = record.value("previous", "");
    const std::string written = record.value("written", "");
    const std::optional<std::string> theme = current_theme(context);
    const std::vector<xdump::action::Claim> claims = xdump::action::other_claims(context, {}, module.name, this->kind(), AnyTheme);
    const std::vector<xdump::action::Claim> owners = xdump::action::remaining(context, claims);
    std::string wanted = previous;

    if (!owners.empty()) {
        // Another module keeps a theme: its own comes back where this one set over it
        const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
        wanted = staying ? staying->record.value("written", "") : "";
        if (wanted.empty() || wanted == written || theme != written) {
            xdump::action::forget_record(module, "boot screen theme left to " + (staying ? staying : &owners.back())->module,
                index, plan);
            return;
        }
    } else {
        const bool ours = !theme.has_value() || *theme == previous || *theme == written
            || std::any_of(claims.begin(), claims.end(), [&](const xdump::action::Claim& claim) {
                return claim.record.value("written", "") == *theme;
            });
        if (previous.empty() || !ours) {
            xdump::action::forget_record(module, "boot screen theme changed since the apply, left as it is", index, plan);
            return;
        }
    }

    xdump::plan::Step step = theme_step(module.name, wanted);

    step.completes = {{"kind", "plymouth"}};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}
