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
#include <optional>
#include <utility>
#include <string>

static constexpr const char* INTERFACE_SCHEMA = "org.gnome.desktop.interface";

static std::string shown(const std::string& schema, const std::string& key) {return schema.empty() ? key : schema + " " + key;}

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
        if (xdump::platform::same_value(*current, entry.value)) continue;

        xdump::plan::Step step;

        step.module = module.name;
        step.title = "set " + shown(entry.schema, entry.key) + " to " + entry.value;
        step.command = xdump::platform::write_command(entry.schema, entry.key, entry.value);
        step.record = {{"kind", "setting"}, {"schema", entry.schema}, {"key", entry.key}, {"previous", *current}};
        plan.steps.push_back(std::move(step));
    }
}

// The previous value is written without looking: several records may hold the same key
void xdump::action::Desktop::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string schema = record.value("schema", "");
    const std::string key = record.value("key", "");
    const std::string previous = record.value("previous", "");

    if (!xdump::platform::read_setting(context.host, schema, key).has_value()) {
        xdump::action::forget_record(module, shown(schema, key) + " is not here anymore", index, plan);
        return;
    }

    xdump::plan::Step step;

    step.module = module.name;
    step.title = "restore " + shown(schema, key);
    step.command = previous.empty() ? xdump::platform::reset_command(schema, key)
        : xdump::platform::write_command(schema, key, previous);
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
