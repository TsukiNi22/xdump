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
##  @file Services.cpp

File Description:
##  Units of systemd: enabled and started, disabled again by the revert
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Services.hpp"
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <string>
#include <vector>

// systemctl of the user or of the system, then the words
static std::vector<std::string> systemctl(const bool user, const std::vector<std::string>& words)
{
    std::vector<std::string> command = {"systemctl"};

    if (user) command.push_back("--user");
    command.insert(command.end(), words.begin(), words.end());
    return command;
}

static bool enabled(xdump::host::IHost& host, const std::string& name, const bool user)
{
    const x::app::CommandResult result = host.query(systemctl(user, {"is-enabled", name}));

    return result.code == 0 && result.output.starts_with("enabled");
}

// A record of the unit
static xdump::action::Matches holding(const std::string& name, const bool user)
{
    return [name, user](const x::app::Value& record) {
        return record.value("name", "") == name && record.value("user", true) == user;
    };
}

void xdump::action::Services::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    for (const xdump::profile::ServiceEntry& service: module.services) {
        ++tally.total;
        if (enabled(context.host, service.name, service.user)) ++tally.set;
    }
}

void xdump::action::Services::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    for (const xdump::profile::ServiceEntry& service: module.services) {
        const x::app::Value like = {{"kind", "service"}, {"name", service.name}, {"user", service.user}};
        const std::vector<x::app::Value> mine =
            xdump::action::own_claims(context, module.name, this->kind(), holding(service.name, service.user));
        const bool unfinished = std::any_of(mine.begin(), mine.end(), [](const x::app::Value& record) {return record.value("unfinished", false);});

        if (!unfinished && enabled(context.host, service.name, service.user)) {
            if (mine.empty() && !xdump::action::other_claims(context, plan, module.name, this->kind(), holding(service.name, service.user)).empty())
                xdump::action::hand_over(module.name, like, service.name, plan);
            continue;
        }
        xdump::plan::Step step;
        step.module = module.name;
        step.title = "enable and start " + service.name;
        step.command = systemctl(service.user, {"enable", "--now", service.name});
        step.root = !service.user;
        // Enabled then not started is possible: the record is there before the step
        if (mine.empty()) {
            step.record = like;
            step.record["unfinished"] = true;
            step.recordedFirst = true;
        }
        step.completes = like;
        plan.steps.push_back(std::move(step));
    }
}

void xdump::action::Services::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string name = record.value("name", "");
    const bool user = record.value("user", true);
    const std::vector<xdump::action::Claim> owners =
        xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(name, user)));

    if (!owners.empty()) {
        const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
        xdump::action::forget_record(module, staying ? name + " stays enabled for " + staying->module
            : name + " is left to " + owners.back().module, index, plan);
        return;
    }
    if (!enabled(context.host, name, user)) {
        xdump::action::forget_record(module, name + " already disabled", index, plan);
        return;
    }
    xdump::plan::Step step;
    step.module = module.name;
    step.title = "disable and stop " + name;
    step.command = systemctl(user, {"disable", "--now", name});
    step.root = !user;
    step.completes = {{"kind", "service"}, {"name", name}, {"user", user}};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
