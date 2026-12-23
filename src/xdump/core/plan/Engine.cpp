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
##  @file Engine.cpp

File Description:
##  State of the modules of a profile and the plans of their apply and revert
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Packages.hpp"
#include "xdump/core/action/Desktop.hpp"
#include "xdump/core/plan/Engine.hpp"
#include "xdump/core/action/Pam.hpp"
#include <x/app/system.hpp>
#include <algorithm>
#include <utility>
#include <chrono>

static std::string joined(const std::vector<std::string>& words)
{
    std::string text;

    for (const std::string& word: words)
        text += (text.empty() ? "" : " ") + word;
    return text;
}

static bool listed(const std::vector<std::string>& list, std::string_view word)
{
    return std::find(list.begin(), list.end(), word) != list.end();
}

std::string xdump::plan::state_name(const xdump::plan::State state)
{
    switch (state) {
        case xdump::plan::State::Set:     return "set";
        case xdump::plan::State::Partly:  return "partly";
        case xdump::plan::State::Absent:  return "absent";
        case xdump::plan::State::Skipped: return "skipped";
        case xdump::plan::State::Unknown: return "unknown";
    }
    return "";
}

std::set<xdump::safety::Risk> xdump::plan::module_risks(const xdump::profile::Module& module)
{
    std::set<xdump::safety::Risk> risks;

    for (const xdump::profile::FileEntry& entry: module.files)
        if (const std::optional<xdump::safety::Risk> risk = xdump::safety::path_risk(entry.target)) risks.insert(*risk);
    if (!module.grub.empty() || !module.plymouth.empty() || !module.bootOrder.empty()) risks.insert(xdump::safety::Risk::Boot);
    if (!module.pam.empty()) risks.insert(xdump::safety::Risk::Login);
    return risks;
}

xdump::plan::Engine::Engine(const xdump::profile::Profile& profile, const xdump::platform::IFamily& family, xdump::host::IHost& host,
    xdump::plan::EngineSettings settings)
: _profile{profile}, _family{family}, _host{host}, _settings{std::move(settings)},
  _journal{this->_settings.state / "journal" / (profile.name() + ".json")},
  _trust{this->_settings.state / "trust.json"}, _actions{xdump::action::make_actions()}
{
    this->_journal.load();
}

bool xdump::plan::Engine::matches(const xdump::profile::Module& module) const
{
    const xdump::profile::Condition& when = module.when;

    if (!when.families.empty() && !listed(when.families, this->_family.name())) return false;
    return when.desktops.empty() || listed(when.desktops, this->_settings.desktop);
}

xdump::plan::Context xdump::plan::Engine::context_(const bool trusted)
{
    const std::chrono::seconds now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch());

    return {
        .profile = this->_profile,
        .family = this->_family,
        .host = this->_host,
        .inventory = this->_inventory,
        .journal = this->_journal,
        .state = this->_settings.state,
        .home = this->_settings.home,
        .systemRoot = this->_settings.systemRoot,
        .desktop = this->_settings.desktop,
        .run = std::to_string(now.count()) + "-" + std::to_string(x::app::process_id()),
        .trusted = trusted,
        .keptPackages = {},
        .keptFlatpaks = {},
        .reverting = {},
        .reverted = {},
    };
}

xdump::plan::State xdump::plan::Engine::state_(const xdump::plan::Context& context, const xdump::profile::Module& module) const
{
    xdump::action::Tally tally;

    if (!this->matches(module)) return xdump::plan::State::Skipped;
    for (const std::unique_ptr<xdump::action::IAction>& action: this->_actions)
        action->check(context, module, tally);

    // A step failed half way: applied again or reverted, never told set
    if (this->_journal.unfinished(module.name)) return xdump::plan::State::Partly;
    if (tally.total == 0) return xdump::plan::State::Unknown;
    if (tally.set == 0) return tally.unknown ? xdump::plan::State::Unknown : xdump::plan::State::Absent;
    if (tally.set == tally.total && !tally.unknown) return xdump::plan::State::Set;
    return xdump::plan::State::Partly;
}

std::vector<xdump::plan::ModuleStatus> xdump::plan::Engine::status(void)
{
    const xdump::plan::Context context = this->context_(this->trusted());
    std::vector<xdump::plan::ModuleStatus> list;

    for (const xdump::profile::Module& module: this->_profile.modules())
        list.push_back({
            .name = module.name,
            .title = module.title,
            .category = module.category,
            .description = module.description,
            .state = this->state_(context, module),
            .applied = this->_journal.applied(module.name),
            .optional = module.optional,
            .risks = xdump::plan::module_risks(module),
        });
    return list;
}

// The named modules and the ones they need, in the order of the profile
std::vector<const xdump::profile::Module*> xdump::plan::Engine::selection_(const std::vector<std::string>& names, xdump::plan::Plan& plan) const
{
    std::vector<const xdump::profile::Module*> list;
    std::vector<std::string> wanted = names;

    for (std::size_t i = 0; i < wanted.size(); ++i) {
        const xdump::profile::Module* module = this->_profile.find(wanted[i]);
        if (module == nullptr)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no module named " + wanted[i]);
        for (const std::string& need: module->needs)
            if (!listed(wanted, need)) wanted.push_back(need);
    }

    for (const xdump::profile::Module& module: this->_profile.modules()) {
        const bool named = listed(wanted, module.name);
        if (!names.empty() && !named) continue;
        if (!this->matches(module)) {
            if (named) plan.notices.push_back(module.name + ": not for this system, skipped");
            continue;
        }
        if (names.empty() && (module.optional || !xdump::plan::module_risks(module).empty())) continue;
        list.push_back(&module);
    }
    return list;
}

xdump::plan::Plan xdump::plan::Engine::apply(const std::vector<std::string>& names)
{
    const xdump::plan::Context context = this->context_(this->trusted());
    xdump::plan::Plan plan;

    for (const xdump::profile::Module* module: this->selection_(names, plan)) {
        const std::set<xdump::safety::Risk> risks = xdump::plan::module_risks(*module);
        if (!risks.empty() && module->applyScript && !module->revertScript) {
            plan.notices.push_back(module->name + ": a boot, udev or login module needs a revert.sh for its apply.sh: refused");
            continue;
        }
        const std::size_t before = plan.steps.size();
        for (const std::unique_ptr<xdump::action::IAction>& action: this->_actions)
            action->plan(context, *module, plan);
        // Only writing the journal is no risk
        const bool changes = std::any_of(plan.steps.begin() + static_cast<std::ptrdiff_t>(before), plan.steps.end(), [](const xdump::plan::Step& step) {
            return step.operation != xdump::plan::Operation::Forget;
        });
        if (changes) plan.risks.insert(risks.begin(), risks.end());
    }
    return plan;
}

xdump::plan::Plan xdump::plan::Engine::revert(const std::vector<std::string>& names)
{
    const std::vector<std::string> applied = this->_journal.modules();
    std::vector<std::string> selected = names.empty() ? applied : names;
    xdump::plan::Context context = this->context_(this->trusted());
    xdump::plan::Plan plan;
    std::vector<std::string> order;

    plan.revert = true;
    for (const std::string& name: selected)
        if (this->_profile.find(name) == nullptr && !listed(applied, name))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no module named " + name);

    // Last applied first: the reverse of the order of the profile, after the modules that left it
    for (const std::string& name: selected)
        if (this->_profile.find(name) == nullptr) order.push_back(name);
    for (auto it = this->_profile.modules().rbegin(); it != this->_profile.modules().rend(); ++it)
        if (listed(selected, it->name)) order.push_back(it->name);

    context.reverting.insert(order.begin(), order.end());
    // What the modules staying applied still need
    for (const xdump::profile::Module& module: this->_profile.modules()) {
        if (listed(selected, module.name) || !listed(applied, module.name)) continue;
        for (const std::string& package: xdump::action::module_packages(module, this->_family.name()))
            (void)context.keptPackages.try_emplace(package, module.name);
        for (const std::string& app: module.flatpaks)
            (void)context.keptFlatpaks.try_emplace(app, module.name);
        std::vector<std::string> gone;
        for (const std::string& need: module.needs)
            if (listed(selected, need)) gone.push_back(need);
        if (!gone.empty()) plan.notices.push_back(module.name + " stays applied but needs: " + joined(gone));
    }

    for (const std::string& name: order) {
        const x::app::Value records = this->_journal.records(name);
        if (records.empty()) {plan.notices.push_back(name + ": nothing applied by xdump"); continue;}

        const xdump::profile::Module* known = this->_profile.find(name);
        xdump::profile::Module gone;
        gone.name = name;
        gone.folder = this->_profile.folder() / "modules" / name;
        const xdump::profile::Module& module = known ? *known : gone;

        for (std::size_t i = records.size(); i-- > 0;) {
            const std::string kind = records[i].value("kind", "");
            const auto it = std::find_if(this->_actions.begin(), this->_actions.end(), [&](const std::unique_ptr<xdump::action::IAction>& action) {
                return action->kind() == kind;
            });
            if (it == this->_actions.end()) plan.notices.push_back(name + ": unknown record in the journal: " + kind);
            else (*it)->revert(context, module, records[i], i, plan);
        }
        (void)context.reverted.insert(name);
    }
    return plan;
}

std::vector<std::string> xdump::plan::Engine::review(void) const
{
    std::vector<std::string> lines;

    for (const xdump::profile::Module& module: this->_profile.modules()) {
        const std::string prefix = module.name + ": ";
        const std::string as = module.rootScript ? " as root" : "";
        std::vector<std::string> missing;

        if (module.applyScript) lines.push_back(prefix + "runs apply.sh" + as);
        if (module.revertScript) lines.push_back(prefix + "runs revert.sh" + as);
        if (module.statusScript) lines.push_back(prefix + "runs status.sh to tell its state");
        const std::vector<std::string> packages = xdump::action::module_packages(module, this->_family.name(), &missing);
        if (!packages.empty()) lines.push_back(prefix + "installs as root: " + joined(packages));
        if (!module.flatpaks.empty()) lines.push_back(prefix + "installs flatpaks: " + joined(module.flatpaks));
        for (const xdump::profile::FileEntry& entry: module.files) {
            const std::optional<xdump::safety::Risk> risk = xdump::safety::path_risk(entry.target);
            lines.push_back(prefix + (entry.mode == xdump::profile::FileMode::Link ? "links " : "writes ") + entry.target
                + (entry.target.starts_with("~/") ? "" : " as root")
                + (risk.has_value() ? " (" + xdump::safety::risk_name(*risk) + ")" : ""));
        }
        for (const xdump::profile::ServiceEntry& service: module.services)
            lines.push_back(prefix + "enables " + service.name + (service.user ? " of the user" : " of the system, as root"));
        for (const xdump::profile::SettingEntry& entry: xdump::action::module_settings(module))
            lines.push_back(prefix + "sets " + (entry.schema.empty() ? "" : entry.schema + " ") + entry.key + " = " + entry.value);
        for (const xdump::profile::ShortcutEntry& entry: module.shortcuts)
            lines.push_back(prefix + "shortcut " + entry.binding + " runs: " + entry.command);
        for (const xdump::profile::GrubEntry& entry: module.grub)
            lines.push_back(prefix + "sets " + entry.name + "=\"" + entry.value + "\" of the boot menu as root (boot)");
        if (!module.plymouth.empty()) lines.push_back(prefix + "sets the boot screen theme " + module.plymouth + " as root (boot)");
        for (std::size_t i = 0; i < module.bootOrder.size(); ++i)
            lines.push_back(prefix + "boot order as root (boot), rank " + std::to_string(i + 1) + ": " + module.bootOrder[i]);
        for (const xdump::profile::PamEntry& entry: module.pam)
            lines.push_back(prefix + "adds to /etc/pam.d/" + entry.service + " as root (login): " + xdump::action::pam_line(entry));
    }
    return lines;
}

void xdump::plan::Engine::refresh(void)
{
    this->_inventory.clear();
    this->_journal.load();
}
