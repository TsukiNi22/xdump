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
##  @file Flatpak.cpp

File Description:
##  Flatpak applications, installed for the user: no root needed
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Flatpak.hpp"
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <string>

static const std::string FlathubRepo = "https://dl.flathub.org/repo/flathub.flatpakrepo";

// A record of the application
static xdump::action::Matches holding(const std::string& app)
{
    return [app](const x::app::Value& record) {return record.value("app", "") == app;};
}

// A step of the plan running `flatpak <word>` whose last argument is `last`
static bool asked(const xdump::plan::Plan& plan, const std::string& word, const std::string& last)
{
    return std::any_of(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        return step.command.size() > 2 && step.command[0] == "flatpak" && step.command[1] == word && step.command.back() == last;
    });
}

void xdump::action::Flatpak::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (module.flatpaks.empty()) return;
    const xdump::platform::PackageSet& installed = context.inventory.flatpaks(context.host);
    for (const std::string& app: module.flatpaks) {
        ++tally.total;
        if (installed.contains(app)) ++tally.set;
    }
}

void xdump::action::Flatpak::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.flatpaks.empty()) return;
    const xdump::platform::PackageSet& installed = context.inventory.flatpaks(context.host);

    bool remote = false; // added by an earlier step of this module
    for (const std::string& app: module.flatpaks) {
        const bool mine = !xdump::action::own_claims(context, module.name, this->kind(), holding(app)).empty();
        if (installed.contains(app)) {
            if (!mine && !xdump::action::other_claims(context, plan, module.name, this->kind(), holding(app)).empty())
                xdump::action::hand_over(module.name, {{"kind", "flatpak"}, {"app", app}}, app, plan);
            continue;
        }
        if (!remote) {
            xdump::plan::Step add;
            add.module = module.name;
            add.title = "add the flathub remote of the user, if missing";
            add.command = {"flatpak", "remote-add", "--user", "--if-not-exists", "flathub", FlathubRepo};
            plan.steps.push_back(std::move(add));
            remote = true;
        }

        xdump::plan::Step step;
        step.module = module.name;
        step.title = "install the flatpak " + app;
        step.command = {"flatpak", "install", "--user", "-y", "--noninteractive", "flathub", app};
        // Another module installs it earlier in the plan: nothing to fail about
        if (asked(plan, "install", app)) step.command.insert(step.command.end() - 2, "--or-update");
        if (!mine) step.record = {{"kind", "flatpak"}, {"app", app}};
        plan.steps.push_back(std::move(step));
    }
}

void xdump::action::Flatpak::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string app = record.value("app", "");
    const std::vector<xdump::action::Claim> owners =
        xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(app)));

    if (!owners.empty()) {
        if (std::any_of(owners.begin(), owners.end(), [&](const xdump::action::Claim& owner) {return !context.reverting.contains(owner.module);}))
            plan.notices.push_back(module.name + ": kept, another applied module needs: " + app);
        xdump::action::forget_record(module, "flatpak " + app + " stays", index, plan);
        return;
    }
    if (context.keptFlatpaks.contains(app)) {
        plan.notices.push_back(module.name + ": kept, another applied module needs: " + app);
        xdump::action::hand_over(context.keptFlatpaks.at(app), record, app, plan);
        xdump::action::forget_record(module, "flatpak " + app + " stays", index, plan);
        return;
    }
    if (!context.inventory.flatpaks(context.host).contains(app)) {
        xdump::action::forget_record(module, "flatpak " + app + " already removed", index, plan);
        return;
    }
    xdump::plan::Step step;
    step.module = module.name;
    step.title = "uninstall the flatpak " + app;
    step.command = {"flatpak", "uninstall", "--user", "-y", "--noninteractive", app};
    step.note = "the data of the application stays in ~/.var/app";
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
