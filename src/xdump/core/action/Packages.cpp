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
##  @file Packages.cpp

File Description:
##  Packages of the distribution: installed by name, reverted by removing what xdump installed
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Packages.hpp"
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <optional>
#include <map>

static std::string joined(const std::vector<std::string>& words)
{
    std::string text;

    for (const std::string& word: words)
        text += (text.empty() ? "" : " ") + word;
    return text;
}

// A record holding the package
static xdump::action::Matches holding(const std::string& name)
{
    return [name](const x::app::Value& record) {
        const x::app::Value names = record.value("names", x::app::Value::array());
        return std::find(names.begin(), names.end(), name) != names.end();
    };
}

std::vector<std::string> xdump::action::module_packages(const xdump::profile::Module& module, std::string_view family,
    std::vector<std::string>* missing)
{
    std::vector<std::string> common = module.packages;
    const std::string key(family);
    std::vector<std::string> names;

    if (module.familyPackages.contains(key))
        common.insert(common.end(), module.familyPackages.at(key).begin(), module.familyPackages.at(key).end());

    for (const std::string& name: common) {
        std::string mapped = name;
        if (module.names.contains(name) && module.names.at(name).contains(key)) mapped = module.names.at(name).at(key);
        if (mapped.empty()) {
            if (missing) missing->push_back(name);
        } else if (std::find(names.begin(), names.end(), mapped) == names.end())
            names.push_back(mapped);
    }
    return names;
}

void xdump::action::Packages::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    const std::vector<std::string> names = xdump::action::module_packages(module, context.family.name());

    if (names.empty()) return;
    const xdump::platform::PackageSet& installed = context.inventory.packages(context.host, context.family);
    for (const std::string& name: names) {
        ++tally.total;
        if (installed.contains(name)) ++tally.set;
    }
}

void xdump::action::Packages::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    std::vector<std::string> none;
    const std::vector<std::string> names = xdump::action::module_packages(module, context.family.name(), &none);
    std::vector<std::string> wanted;
    std::vector<std::string> shared; // there, another module installed them

    if (!none.empty())
        plan.notices.push_back(module.name + ": no package on " + std::string(context.family.name()) + " for: " + joined(none));
    if (names.empty()) return;

    const xdump::platform::PackageSet& installed = context.inventory.packages(context.host, context.family);
    for (const std::string& name: names) {
        // Each module asks for its own, even when an earlier step installs it: that step may fail
        if (!installed.contains(name)) wanted.push_back(name);
        else if (xdump::action::own_claims(context, module.name, this->kind(), holding(name)).empty()
            && !xdump::action::other_claims(context, plan, module.name, this->kind(), holding(name)).empty())
            shared.push_back(name);
    }
    if (!shared.empty())
        xdump::action::hand_over(module.name, {{"kind", "packages"}, {"names", shared}}, joined(shared), plan);
    if (wanted.empty()) return;

    // The names the repositories don't know are left out, so one of them doesn't stop the others
    const std::optional<xdump::platform::PackageSet> available = context.family.parseAvailable(context.host.query(context.family.availableCommand(wanted)));
    if (available.has_value()) {
        std::vector<std::string> unknown;
        for (const std::string& name: wanted)
            if (!available->contains(name)) unknown.push_back(name);
        std::erase_if(wanted, [&](const std::string& name) {return !available->contains(name);});
        if (!unknown.empty()) plan.notices.push_back(module.name + ": not found in the repositories, skipped: " + joined(unknown));
    }
    if (wanted.empty()) return;

    xdump::plan::Step step;
    step.module = module.name;
    step.title = "install " + joined(wanted);
    step.command = context.family.installCommand(wanted);
    step.root = true;
    std::vector<std::string> fresh = wanted;
    std::erase_if(fresh, [&](const std::string& name) {
        return !xdump::action::own_claims(context, module.name, this->kind(), holding(name)).empty();
    });
    if (!fresh.empty()) step.record = {{"kind", "packages"}, {"names", fresh}};
    plan.steps.push_back(std::move(step));
}

void xdump::action::Packages::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const xdump::platform::PackageSet& installed = context.inventory.packages(context.host, context.family);
    std::map<std::string, std::vector<std::string>> kept; // owner -> packages
    std::vector<std::string> names;
    std::vector<std::string> staying; // owned by a module which stays applied
    bool owned = false;               // by another module too

    for (const x::app::Value& value: record.value("names", x::app::Value::array())) {
        if (!value.is_string()) continue;
        const std::string name = value.get<std::string>();
        const std::vector<xdump::action::Claim> owners =
            xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(name)));
        if (!owners.empty()) {
            owned = true;
            if (std::any_of(owners.begin(), owners.end(), [&](const xdump::action::Claim& owner) {return !context.reverting.contains(owner.module);}))
                staying.push_back(name);
        } else if (context.keptPackages.contains(name))
            kept[context.keptPackages.at(name)].push_back(name);
        else if (installed.contains(name))
            names.push_back(name);
    }
    if (!staying.empty())
        plan.notices.push_back(module.name + ": kept, another applied module needs: " + joined(staying));
    for (const auto &[owner, packages]: kept) {
        plan.notices.push_back(module.name + ": kept, another applied module needs: " + joined(packages));
        xdump::action::hand_over(owner, {{"kind", "packages"}, {"names", packages}}, joined(packages), plan);
    }
    if (names.empty()) {
        xdump::action::forget_record(module, kept.empty() && !owned ? "packages already removed" : "nothing left to remove", index, plan);
        return;
    }

    xdump::plan::Step step;
    step.module = module.name;
    step.title = "remove " + joined(names);
    step.command = context.family.removeCommand(names);
    step.root = true;
    step.note = "what depends on these packages is removed too, their configuration files stay";
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
