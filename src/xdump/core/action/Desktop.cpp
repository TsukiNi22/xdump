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
##  @file Desktop.cpp

File Description:
##  Theme and settings of the desktop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include "xdump/core/action/Desktop.hpp"
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <string>

static constexpr const char* INTERFACE_SCHEMA = "org.gnome.desktop.interface";

static std::string shown(const std::string& schema, const std::string& key) {return schema.empty() ? key : schema + " " + key;}

// A record of the setting
static xdump::action::Matches holding(const std::string& schema, const std::string& key)
{
    return [schema, key](const x::app::Value& record) {return record.value("schema", "") == schema && record.value("key", "") == key;};
}

std::vector<xdump::profile::SettingEntry> xdump::action::module_settings(const xdump::profile::Module& module)
{
    const std::pair<const char*, const std::string*> theme[] = {{"color-scheme", &module.theme.colorScheme},
        {"gtk-theme", &module.theme.gtk}, {"icon-theme", &module.theme.icons}, {"cursor-theme", &module.theme.cursor}};
    std::vector<xdump::profile::SettingEntry> entries;

    for (const auto &[key, name]: theme)
        if (!name->empty()) entries.push_back({INTERFACE_SCHEMA, key, xdump::platform::quoted(*name)});
    entries.insert(entries.end(), module.settings.begin(), module.settings.end());
    return entries;
}

void xdump::action::Desktop::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    for (const xdump::profile::SettingEntry& entry: xdump::action::module_settings(module)) {
        const std::optional<std::string> current = xdump::platform::read_setting(context.host, entry.schema, entry.key);

        ++tally.total;
        if (!current.has_value()) tally.unknown = true;
        else if (xdump::platform::same_value(*current, entry.value)) ++tally.set;
    }
}

void xdump::action::Desktop::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    for (const xdump::profile::SettingEntry& entry: xdump::action::module_settings(module)) {
        const std::optional<std::string> current = xdump::platform::read_setting(context.host, entry.schema, entry.key);

        if (!current.has_value()) {
            plan.notices.push_back(module.name + ": no setting " + shown(entry.schema, entry.key) + " here, left out");
            continue;
        }
        const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(entry.schema, entry.key));
        const std::vector<xdump::action::Claim> others =
            xdump::action::other_claims(context, plan, module.name, this->kind(), holding(entry.schema, entry.key));
        xdump::action::note_conflict(others, module.name, shown(entry.schema, entry.key), [&](const x::app::Value& other) {
            const std::string written = other.value("written", "");
            return !written.empty() && !xdump::platform::same_value(written, entry.value);
        }, plan);

        // What was there before xdump is kept once, by whoever wrote first
        const x::app::Value* first = xdump::action::first_claim(mine, others);
        const x::app::Value record = {{"kind", "setting"}, {"schema", entry.schema}, {"key", entry.key},
            {"previous", first ? first->value("previous", "") : *current}, {"written", entry.value}};
        // An earlier step of the plan may set another value: this one is then written after it
        const std::optional<std::string> earlier =
            xdump::action::planned_argument(plan, xdump::platform::write_command(entry.schema, entry.key, ""));

        if (xdump::platform::same_value(*current, entry.value) && (!earlier || xdump::platform::same_value(*earlier, entry.value))) {
            if (mine.empty() && !others.empty())
                xdump::action::hand_over(module.name, record, shown(entry.schema, entry.key), plan);
            continue;
        }

        xdump::plan::Step step;

        step.module = module.name;
        step.title = "set " + shown(entry.schema, entry.key) + " to " + entry.value;
        step.command = xdump::platform::write_command(entry.schema, entry.key, entry.value);
        if (std::none_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {return old.value("written", "") == entry.value;}))
            step.record = record;
        plan.steps.push_back(std::move(step));
    }
}

// The previous value is written without looking: several records of the module may hold the same key
void xdump::action::Desktop::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string schema = record.value("schema", "");
    const std::string key = record.value("key", "");
    const std::string previous = record.value("previous", "");

    const std::optional<std::string> current = xdump::platform::read_setting(context.host, schema, key);

    if (!current.has_value()) {
        xdump::action::forget_record(module, shown(schema, key) + " is not here anymore", index, plan);
        return;
    }

    const std::vector<xdump::action::Claim> owners =
        xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(schema, key)));
    xdump::plan::Step step;

    step.module = module.name;
    step.consumes = index;
    if (!owners.empty()) {
        // A module staying applied keeps the key: its value comes back where this one wrote over it
        const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
        const std::string written = record.value("written", "");
        const std::string theirs = staying ? staying->record.value("written", "") : "";

        if (theirs.empty() || !xdump::platform::same_value(*current, written) || xdump::platform::same_value(theirs, written)) {
            xdump::action::forget_record(module, shown(schema, key) + " is left to " + (staying ? staying : &owners.back())->module,
                index, plan);
            return;
        }
        step.title = "set " + shown(schema, key) + " back to " + theirs + ", the value of " + staying->module;
        step.command = xdump::platform::write_command(schema, key, theirs);
    } else {
        step.title = "restore " + shown(schema, key);
        step.command = previous.empty() ? xdump::platform::reset_command(schema, key)
            : xdump::platform::write_command(schema, key, previous);
    }
    plan.steps.push_back(std::move(step));
}
