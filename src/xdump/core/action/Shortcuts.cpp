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
##  @file Shortcuts.cpp

File Description:
##  Custom keyboard shortcuts of GNOME
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include "xdump/core/action/Shortcuts.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

// The list of the shortcuts as the plan leaves it: an earlier step may already change it
static std::optional<std::vector<std::string>> listed_paths(const xdump::plan::Context& context, const xdump::plan::Plan& plan)
{
    for (auto it = plan.steps.rbegin(); it != plan.steps.rend(); ++it) {
        const std::vector<std::string>& command = it->command;
        if (command.size() == 5 && command[1] == "set" && command[2] == xdump::action::SHORTCUTS_SCHEMA
                && command[3] == xdump::action::SHORTCUTS_KEY)
            return xdump::platform::list_items(command[4]);
    }

    const std::optional<std::string> value = xdump::platform::read_setting(context.host,
        xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY);

    if (!value.has_value()) return std::nullopt;
    return xdump::platform::list_items(*value);
}

static std::string field(const xdump::plan::Context& context, const std::string& path, const std::string& key)
{
    const std::optional<std::string> value = xdump::platform::read_setting(context.host, xdump::action::SHORTCUT_SCHEMA + path, key);

    return value.has_value() ? xdump::platform::unquoted(*value) : std::string();
}

// Whatever its path: a shortcut made by hand with the same content counts
static bool present(const xdump::plan::Context& context, const std::vector<std::string>& paths, const xdump::profile::ShortcutEntry& entry)
{
    return std::any_of(paths.begin(), paths.end(), [&](const std::string& path) {
        return field(context, path, "binding") == entry.binding && field(context, path, "command") == entry.command
            && field(context, path, "name") == entry.name;
    });
}

static xdump::plan::Step write_step(const std::string& module, std::string title, const std::string& schema,
    const std::string& key, const std::string& value)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = std::move(title);
    step.command = xdump::platform::write_command(schema, key, value);
    return step;
}

static bool contains(const std::vector<std::string>& paths, const std::string& path)
{
    return std::find(paths.begin(), paths.end(), path) != paths.end();
}

void xdump::action::Shortcuts::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (module.shortcuts.empty()) return;

    const std::optional<std::string> value = xdump::platform::read_setting(context.host,
        xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY);
    const std::vector<std::string> paths = xdump::platform::list_items(value.value_or(""));

    for (const xdump::profile::ShortcutEntry& entry: module.shortcuts) {
        ++tally.total;
        if (!value.has_value()) tally.unknown = true;
        else if (present(context, paths, entry)) ++tally.set;
    }
}

void xdump::action::Shortcuts::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.shortcuts.empty()) return;

    std::optional<std::vector<std::string>> paths = listed_paths(context, plan);

    if (!paths.has_value()) {
        plan.notices.push_back(module.name + ": no custom shortcuts on this desktop, left out");
        return;
    }
    for (const xdump::profile::ShortcutEntry& entry: module.shortcuts) {
        if (present(context, *paths, entry)) continue;

        const std::string path = xdump::action::shortcut_path(entry.name);
        const std::string schema = xdump::action::SHORTCUT_SCHEMA + path;
        const std::string title = "shortcut " + entry.name + ": ";
        const bool known = contains(*paths, path);
        xdump::plan::Step first = write_step(module.name, title + "name", schema, "name", xdump::platform::quoted(entry.name));

        // Recorded at the first step: a shortcut left half made can be reverted
        first.record = {{"kind", "shortcut"}, {"path", path}, {"name", entry.name}, {"listed", known}};
        if (known)
            first.record["previous"] = {{"name", field(context, path, "name")}, {"command", field(context, path, "command")},
                {"binding", field(context, path, "binding")}};
        plan.steps.push_back(std::move(first));
        plan.steps.push_back(write_step(module.name, title + "runs " + entry.command, schema, "command",
            xdump::platform::quoted(entry.command)));
        plan.steps.push_back(write_step(module.name, title + "keys " + entry.binding, schema, "binding",
            xdump::platform::quoted(entry.binding)));
        if (known) continue;
        paths->push_back(path);
        plan.steps.push_back(write_step(module.name, title + "added to the list", xdump::action::SHORTCUTS_SCHEMA,
            xdump::action::SHORTCUTS_KEY, xdump::platform::list_value(*paths)));
    }
}

void xdump::action::Shortcuts::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string path = record.value("path", "");
    const std::string schema = xdump::action::SHORTCUT_SCHEMA + path;
    const std::string title = "shortcut " + record.value("name", "") + ": ";
    std::optional<std::vector<std::string>> paths = listed_paths(context, plan);

    if (!paths.has_value()) {
        xdump::action::forget_record(module, title + "no custom shortcuts on this desktop", index, plan);
        return;
    }
    // It was there before apply: its content is put back
    if (record.value("listed", false)) {
        const x::app::Value previous = record.value("previous", x::app::Value::object());

        for (const char* key: {"name", "command", "binding"})
            plan.steps.push_back(write_step(module.name, title + "restore its " + key, schema, key,
                xdump::platform::quoted(previous.value(key, ""))));
        plan.steps.back().consumes = index;
        return;
    }
    if (std::erase(*paths, path) > 0)
        plan.steps.push_back(write_step(module.name, title + "taken out of the list", xdump::action::SHORTCUTS_SCHEMA,
            xdump::action::SHORTCUTS_KEY, xdump::platform::list_value(*paths)));

    xdump::plan::Step step;

    step.module = module.name;
    step.title = title + "removed";
    step.command = {"gsettings", "reset-recursively", schema};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
