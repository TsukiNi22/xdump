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
#include "xdump/core/action/claims.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

// The list of the shortcuts as the plan leaves it: an earlier step may already change it
static std::optional<std::vector<std::string>> listed_paths(const xdump::plan::Context& context, const xdump::plan::Plan& plan)
{
    const std::optional<std::string> planned = xdump::action::planned_argument(plan,
        xdump::platform::write_command(xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY, ""));

    if (planned.has_value()) return xdump::platform::list_items(*planned);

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

// The field as the plan leaves it
static std::string planned_field(const xdump::plan::Context& context, const xdump::plan::Plan& plan, const std::string& path,
    const std::string& key)
{
    const std::optional<std::string> planned = xdump::action::planned_argument(plan,
        xdump::platform::write_command(xdump::action::SHORTCUT_SCHEMA + path, key, ""));

    return planned.has_value() ? xdump::platform::unquoted(*planned) : field(context, path, key);
}

static x::app::Value fields(const xdump::plan::Context& context, const xdump::plan::Plan& plan, const std::string& path)
{
    return {{"name", planned_field(context, plan, path, "name")}, {"command", planned_field(context, plan, path, "command")},
        {"binding", planned_field(context, plan, path, "binding")}};
}

// A record of the shortcut of this path
static xdump::action::Matches holding(const std::string& path)
{
    return [path](const x::app::Value& record) {return record.value("path", "") == path;};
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

// The list is written from the one on disk when the step runs: never with an entry an earlier step failed to make
static void from_disk(xdump::plan::Step& step, const std::string& path, const bool listed)
{
    step.prepare = [path, listed](xdump::plan::Step& written, const xdump::plan::Journal&, xdump::host::IHost& host) {
        const std::optional<std::string> value = xdump::platform::read_setting(host,
            xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY);
        if (!value.has_value()) return false;
        std::vector<std::string> paths = xdump::platform::list_items(*value);
        if (!listed) (void)std::erase(paths, path);
        else if (!contains(paths, path)) paths.push_back(path);
        written.command = xdump::platform::write_command(xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY,
            xdump::platform::list_value(paths));
        return true;
    };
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

    const std::vector<std::string> real = xdump::platform::list_items(xdump::platform::read_setting(context.host,
        xdump::action::SHORTCUTS_SCHEMA, xdump::action::SHORTCUTS_KEY).value_or(""));

    for (const xdump::profile::ShortcutEntry& entry: module.shortcuts) {
        const std::string path = xdump::action::shortcut_path(entry.name);
        const std::string schema = xdump::action::SHORTCUT_SCHEMA + path;
        const std::string title = "shortcut " + entry.name + ": ";
        const x::app::Value wanted = {{"name", entry.name}, {"command", entry.command}, {"binding", entry.binding}};
        const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(path));
        const std::vector<xdump::action::Claim> others =
            xdump::action::other_claims(context, plan, module.name, this->kind(), holding(path));
        xdump::action::note_conflict(others, module.name, "the shortcut " + entry.name, [&](const x::app::Value& other) {
            return other.contains("written") && other.at("written") != wanted;
        }, plan);

        // What was there before xdump is kept once, by whoever wrote first
        const x::app::Value* first = xdump::action::first_claim(mine, others);
        const bool listed = first ? first->value("listed", false) : contains(real, path);
        x::app::Value record = {{"kind", "shortcut"}, {"path", path}, {"name", entry.name}, {"listed", listed}, {"written", wanted}};
        if (listed)
            record["previous"] = first ? first->value("previous", x::app::Value::object()) : fields(context, {}, path);

        // An earlier step of the plan may write other fields here: these ones are then written after them
        const bool overridden = others.empty() ? false : fields(context, plan, path) != wanted
            && std::any_of(others.begin(), others.end(), [&](const xdump::action::Claim& other) {
                return other.record.value("written", x::app::Value::object()) != wanted;
            });
        if (present(context, *paths, entry) && !overridden) {
            if (mine.empty() && !others.empty())
                xdump::action::hand_over(module.name, record, title + wanted.value("binding", ""), plan);
            continue;
        }

        // Recorded at the first step: a shortcut left half made can be reverted
        xdump::plan::Step name = write_step(module.name, title + "name", schema, "name", xdump::platform::quoted(entry.name));
        if (std::none_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {return old.value("written", x::app::Value()) == wanted;}))
            name.record = std::move(record);
        plan.steps.push_back(std::move(name));
        plan.steps.push_back(write_step(module.name, title + "runs " + entry.command, schema, "command",
            xdump::platform::quoted(entry.command)));
        plan.steps.push_back(write_step(module.name, title + "keys " + entry.binding, schema, "binding",
            xdump::platform::quoted(entry.binding)));

        // Listed last, once the entry is complete
        if (contains(real, path)) continue;
        if (!contains(*paths, path)) paths->push_back(path);
        plan.steps.push_back(write_step(module.name, title + "added to the list", xdump::action::SHORTCUTS_SCHEMA,
            xdump::action::SHORTCUTS_KEY, xdump::platform::list_value(*paths)));
        from_disk(plan.steps.back(), path, true);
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
    const std::vector<xdump::action::Claim> owners =
        xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(path)));
    if (!owners.empty()) {
        // A module staying applied keeps the shortcut: its content comes back where this one wrote over it
        const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
        const x::app::Value written = record.value("written", x::app::Value::object());
        const x::app::Value theirs = staying ? staying->record.value("written", x::app::Value::object()) : x::app::Value::object();

        if (theirs.empty() || theirs == written || fields(context, {}, path) != written) {
            xdump::action::forget_record(module, title + "left to " + (staying ? staying : &owners.back())->module, index, plan);
            return;
        }
        for (const char* key: {"name", "command", "binding"})
            plan.steps.push_back(write_step(module.name, title + "back to the " + key + " of " + staying->module, schema, key,
                xdump::platform::quoted(theirs.value(key, ""))));
        plan.steps.back().consumes = index;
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
    if (std::erase(*paths, path) > 0) {
        plan.steps.push_back(write_step(module.name, title + "taken out of the list", xdump::action::SHORTCUTS_SCHEMA,
            xdump::action::SHORTCUTS_KEY, xdump::platform::list_value(*paths)));
        from_disk(plan.steps.back(), path, false);
    }

    xdump::plan::Step step;

    step.module = module.name;
    step.title = title + "removed";
    step.command = {"gsettings", "reset-recursively", schema};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}
