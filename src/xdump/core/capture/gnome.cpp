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
##  @file gnome.cpp

File Description:
##  What capture takes from the desktop of GNOME
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include "xdump/core/action/Shortcuts.hpp"
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/safety/secrets.hpp"
#include "xdump/core/capture/gnome.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <array>
#include <set>

static constexpr const char* INTERFACE_SCHEMA = "org.gnome.desktop.interface";

// The preferences looked for, schema and key: a short list of what people change
static constexpr std::array<std::pair<const char*, const char*>, 7> PREFERENCES = {{
    {"org.gnome.desktop.interface", "clock-show-weekday"},
    {"org.gnome.desktop.interface", "show-battery-percentage"},
    {"org.gnome.desktop.interface", "enable-hot-corners"},
    {"org.gnome.desktop.peripherals.touchpad", "tap-to-click"},
    {"org.gnome.desktop.peripherals.touchpad", "natural-scroll"},
    {"org.gnome.desktop.wm.preferences", "button-layout"},
    {"org.gnome.shell", "favorite-apps"}}};

static bool one_line(const std::string& text) {return !text.empty() && text.find('\n') == std::string::npos;}

static std::string text_of(xdump::host::IHost& host, const std::string& schema, const std::string& key)
{
    const std::optional<std::string> value = xdump::platform::read_setting(host, schema, key);

    return value.has_value() ? xdump::platform::unquoted(*value) : std::string();
}

static void take_theme(xdump::host::IHost& host, x::app::Value& values, xdump::capture::Result& result)
{
    const std::pair<const char*, const char*> keys[] = {{"color-scheme", "color-scheme"}, {"gtk", "gtk-theme"},
        {"icons", "icon-theme"}, {"cursor", "cursor-theme"}};

    for (const auto &[name, key]: keys) {
        const std::string value = text_of(host, INTERFACE_SCHEMA, key);
        if (!one_line(value) || value.size() > 200) continue;
        values["theme"][name] = value;
        ++result.settings;
    }
}

static void take_preferences(xdump::host::IHost& host, x::app::Value& values, xdump::capture::Result& result)
{
    for (const auto &[schema, key]: PREFERENCES) {
        const std::optional<std::string> value = xdump::platform::read_setting(host, schema, key);
        if (!value.has_value() || !one_line(*value) || value->size() > 4096) continue;
        values["settings"].push_back({{"schema", schema}, {"key", key}, {"value", *value}});
        ++result.settings;
    }
}

static void take_shortcuts(xdump::host::IHost& host, x::app::Value& values, xdump::capture::Result& result)
{
    const std::optional<std::string> list = xdump::platform::read_setting(host, xdump::action::SHORTCUTS_SCHEMA,
        xdump::action::SHORTCUTS_KEY);
    std::set<std::string> names;

    if (!list.has_value()) return;
    for (const std::string& path: xdump::platform::list_items(*list)) {
        const std::string schema = xdump::action::SHORTCUT_SCHEMA + path;
        const std::string name = text_of(host, schema, "name");
        const std::string binding = text_of(host, schema, "binding");
        const std::string command = text_of(host, schema, "command");

        if (!one_line(name) || name.size() > 100 || !one_line(binding) || !one_line(command)) continue;
        if (xdump::safety::slug(name).empty() || !names.insert(xdump::safety::slug(name)).second) {
            result.notes.push_back("shortcut " + name + ": left out, name already taken or without a letter");
            continue;
        }

        const std::vector<xdump::safety::Finding> findings = xdump::safety::scan_text(command, "shortcut " + name);

        for (const xdump::safety::Finding& finding: findings)
            result.notes.push_back(xdump::safety::finding_line(finding) + (finding.blocking ? ", left out" : ", kept: check it"));
        if (xdump::safety::blocks(findings)) continue;
        values["shortcuts"].push_back({{"name", name}, {"binding", binding}, {"command", command}});
        ++result.shortcuts;
    }
}

x::app::Value xdump::capture::capture_desktop(xdump::host::IHost& host, xdump::capture::Result& result)
{
    x::app::Value values = x::app::Value::object();

    // Without this key there is no GNOME to read
    if (!xdump::platform::read_setting(host, INTERFACE_SCHEMA, "color-scheme").has_value()) return values;
    take_theme(host, values, result);
    take_preferences(host, values, result);
    take_shortcuts(host, values, result);
    return values;
}
