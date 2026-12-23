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
#include <algorithm>
#include <string>

static const std::string FlathubRepo = "https://dl.flathub.org/repo/flathub.flatpakrepo";

// Already asked by an earlier step of the plan
static bool planned(const xdump::plan::Plan& plan, const std::string& app)
{
    return std::any_of(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        return step.record.is_object() && step.record.value("kind", "") == "flatpak" && step.record.value("app", "") == app;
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

    for (const std::string& app: module.flatpaks) {
        if (installed.contains(app) || planned(plan, app)) continue;
        const bool remote = std::any_of(plan.steps.begin(), plan.steps.end(), [](const xdump::plan::Step& step) {
            return step.command.size() > 1 && step.command[0] == "flatpak" && step.command[1] == "remote-add";
        });
        if (!remote) {
            xdump::plan::Step add;
            add.module = module.name;
            add.title = "add the flathub remote of the user, if missing";
            add.command = {"flatpak", "remote-add", "--user", "--if-not-exists", "flathub", FlathubRepo};
            plan.steps.push_back(std::move(add));
        }

        xdump::plan::Step step;
        step.module = module.name;
        step.title = "install the flatpak " + app;
        step.command = {"flatpak", "install", "--user", "-y", "--noninteractive", "flathub", app};
        step.record = {{"kind", "flatpak"}, {"app", app}};
        plan.steps.push_back(std::move(step));
    }
}

void xdump::action::Flatpak::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string app = record.value("app", "");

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
