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
##  @file reader.cpp

File Description:
##  Reading of module.toml and of the values of a TOML file, with errors that name the key
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/profile/reader.hpp"
#include <x/app/settings/Document.hpp>
#include <system_error>
#include <algorithm>
#include <utility>

_noreturn static void invalid(std::string_view where, std::string_view message)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, std::string(where) + ": " + std::string(message));
}

std::string xdump::profile::read_string(const x::app::Value& table, std::string_view key, std::string_view where, std::string fallback)
{
    if (!table.contains(key)) return fallback;
    const x::app::Value& value = table.at(std::string(key));
    if (!value.is_string()) invalid(where, std::string(key) + " must be a string");
    return value.get<std::string>();
}

bool xdump::profile::read_bool(const x::app::Value& table, std::string_view key, std::string_view where, const bool fallback)
{
    if (!table.contains(key)) return fallback;
    const x::app::Value& value = table.at(std::string(key));
    if (!value.is_boolean()) invalid(where, std::string(key) + " must be true or false");
    return value.get<bool>();
}

std::vector<std::string> xdump::profile::read_list(const x::app::Value& table, std::string_view key, std::string_view where)
{
    std::vector<std::string> list;

    if (!table.contains(key)) return list;
    const x::app::Value& values = table.at(std::string(key));
    if (!values.is_array()) invalid(where, std::string(key) + " must be a list");
    for (const x::app::Value& value: values) {
        if (!value.is_string()) invalid(where, std::string(key) + " must be a list of strings");
        list.push_back(value.get<std::string>());
    }
    return list;
}

// Names given to commands: nothing that could be read as an option
static std::vector<std::string> read_tokens(const x::app::Value& table, std::string_view key, std::string_view where)
{
    std::vector<std::string> list = xdump::profile::read_list(table, key, where);

    for (const std::string& word: list)
        if (!xdump::safety::is_token(word)) invalid(where, "invalid name in " + std::string(key) + ": '" + word + "'");
    return list;
}

xdump::profile::NameTable xdump::profile::read_names(const x::app::Value& table, std::string_view where)
{
    xdump::profile::NameTable names;

    if (!table.contains("names")) return names;
    const x::app::Value& entries = table.at("names");
    if (!entries.is_object()) invalid(where, "names must be a table");
    for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
        if (!entry.value().is_object()) invalid(where, "names." + entry.key() + " must be a table");
        for (auto family = entry.value().begin(); family != entry.value().end(); ++family) {
            if (!family.value().is_string()) invalid(where, "names." + entry.key() + " must give strings");
            const std::string package = family.value().get<std::string>();
            if (!package.empty() && !xdump::safety::is_token(package)) invalid(where, "invalid package name: '" + package + "'");
            names[entry.key()][family.key()] = package;
        }
    }
    return names;
}

xdump::profile::Condition xdump::profile::read_condition(const x::app::Value& table, std::string_view where)
{
    xdump::profile::Condition condition;

    if (!table.contains("when")) return condition;
    const x::app::Value& when = table.at("when");
    if (!when.is_object()) invalid(where, "when must be a table");
    condition.families = xdump::profile::read_list(when, "family", where);
    condition.desktops = xdump::profile::read_list(when, "desktop", where);
    return condition;
}

static std::vector<x::app::Value> read_tables(const x::app::Value& table, std::string_view key, std::string_view where)
{
    std::vector<x::app::Value> tables;

    if (!table.contains(key)) return tables;
    const x::app::Value& values = table.at(std::string(key));
    if (!values.is_array()) invalid(where, "[[" + std::string(key) + "]] expected");
    for (const x::app::Value& value: values) {
        if (!value.is_object()) invalid(where, "[[" + std::string(key) + "]] expected");
        tables.push_back(value);
    }
    return tables;
}

static void read_packages(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    if (!values.contains("packages")) return;
    const x::app::Value& packages = values.at("packages");
    if (packages.is_array()) {module.packages = read_tokens(values, "packages", where); return;}
    if (!packages.is_object()) invalid(where, "packages must be a list or a table");

    module.packages = read_tokens(packages, "all", where);
    for (const std::string_view family: {"fedora", "debian", "arch"}) {
        std::vector<std::string> list = read_tokens(packages, family, where);
        if (!list.empty()) module.familyPackages[std::string(family)] = std::move(list);
    }
}

static void read_files(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    for (const x::app::Value& table: read_tables(values, "files", where)) {
        xdump::profile::FileEntry entry;
        entry.source = xdump::profile::read_string(table, "source", where);
        entry.target = xdump::profile::read_string(table, "target", where);
        const std::string mode = xdump::profile::read_string(table, "mode", where, "copy");

        if (!xdump::safety::is_inside(entry.source)) invalid(where, "files.source must be a path of the profile: '" + entry.source + "'");
        const std::filesystem::path target(entry.target);
        const bool fromHome = entry.target.starts_with("~/") && xdump::safety::is_inside(entry.target.substr(2));
        const bool absolute = target.is_absolute() && std::all_of(target.begin(), target.end(), [](const std::filesystem::path& part) {return part != "..";});
        if (!fromHome && !absolute) invalid(where, "files.target must be absolute or begin with ~/: '" + entry.target + "'");
        if (mode != "copy" && mode != "link") invalid(where, "files.mode is copy or link");
        entry.mode = (mode == "link") ? xdump::profile::FileMode::Link : xdump::profile::FileMode::Copy;
        module.files.push_back(std::move(entry));
    }
}

static void read_services(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    for (const x::app::Value& table: read_tables(values, "services", where)) {
        xdump::profile::ServiceEntry entry;
        entry.name = xdump::profile::read_string(table, "name", where);
        const std::string scope = xdump::profile::read_string(table, "scope", where, "user");

        if (!xdump::safety::is_token(entry.name)) invalid(where, "invalid unit name: '" + entry.name + "'");
        if (scope != "user" && scope != "system") invalid(where, "services.scope is user or system");
        entry.user = (scope == "user");
        module.services.push_back(std::move(entry));
    }
}

// One line of text, not empty, at most `size` bytes
static bool single_line(const std::string& text, const std::size_t size)
{
    return !text.empty() && text.size() <= size && text.find_first_of(std::string_view("\n\r\0", 3)) == std::string::npos;
}

static void read_theme(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    if (!values.contains("theme")) return;

    const x::app::Value& theme = values.at("theme");

    if (!theme.is_object()) invalid(where, "theme must be a table");
    module.theme.colorScheme = xdump::profile::read_string(theme, "color-scheme", where);
    module.theme.gtk = xdump::profile::read_string(theme, "gtk", where);
    module.theme.icons = xdump::profile::read_string(theme, "icons", where);
    module.theme.cursor = xdump::profile::read_string(theme, "cursor", where);
    for (const std::string* name: {&module.theme.gtk, &module.theme.icons, &module.theme.cursor})
        if (!name->empty() && !single_line(*name, 200)) invalid(where, "invalid theme name");

    const std::string& scheme = module.theme.colorScheme;

    if (!scheme.empty() && scheme != "default" && scheme != "prefer-dark" && scheme != "prefer-light")
        invalid(where, "theme.color-scheme is default, prefer-dark or prefer-light");
}

// A boolean or a number of TOML is its text
static std::string read_value(const x::app::Value& table, std::string_view where)
{
    if (!table.contains("value")) invalid(where, "settings.value is missing");

    const x::app::Value& value = table.at("value");

    if (value.is_boolean() || value.is_number()) return value.dump();
    if (!value.is_string() || !single_line(value.get<std::string>(), 4096))
        invalid(where, "settings.value is one line of text, a number or true / false");
    return value.get<std::string>();
}

static void read_settings(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    for (const x::app::Value& table: read_tables(values, "settings", where)) {
        xdump::profile::SettingEntry entry;
        const std::string path = xdump::profile::read_string(table, "dconf", where);

        entry.value = read_value(table, where);
        if (!path.empty()) {
            if (!path.starts_with('/') || path.ends_with('/') || !xdump::safety::is_token(path))
                invalid(where, "settings.dconf is the path of a key: '" + path + "'");
            entry.key = path;
        } else {
            entry.schema = xdump::profile::read_string(table, "schema", where);
            entry.key = xdump::profile::read_string(table, "key", where);
            if (!xdump::safety::is_token(entry.schema) || !xdump::safety::is_token(entry.key))
                invalid(where, "settings needs schema and key, or dconf: '" + entry.schema + " " + entry.key + "'");
        }
        module.settings.push_back(std::move(entry));
    }
}

static void read_shortcuts(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    for (const x::app::Value& table: read_tables(values, "shortcuts", where)) {
        xdump::profile::ShortcutEntry entry;

        entry.name = xdump::profile::read_string(table, "name", where);
        entry.binding = xdump::profile::read_string(table, "binding", where);
        entry.command = xdump::profile::read_string(table, "command", where);
        if (!single_line(entry.name, 100) || xdump::safety::slug(entry.name).empty())
            invalid(where, "shortcuts.name is one line with a letter or a digit");
        if (!single_line(entry.binding, 100)) invalid(where, "shortcuts.binding is missing: " + entry.name);
        if (!single_line(entry.command, 4096)) invalid(where, "shortcuts.command is missing: " + entry.name);
        module.shortcuts.push_back(std::move(entry));
    }
}

static void read_grub(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    if (!values.contains("grub")) return;

    const x::app::Value& grub = values.at("grub");

    if (!grub.is_object()) invalid(where, "grub must be a table");
    for (auto variable = grub.begin(); variable != grub.end(); ++variable) {
        if (!xdump::safety::is_grub_name(variable.key())) invalid(where, "grub takes GRUB_ variables: '" + variable.key() + "'");
        const x::app::Value& value = variable.value();
        std::string text;

        if (value.is_boolean() || value.is_number()) text = value.dump();
        else if (value.is_string()) text = value.get<std::string>();
        else invalid(where, "grub." + variable.key() + " is a text, a number or true / false");
        if (!xdump::safety::is_grub_value(text)) invalid(where, "grub." + variable.key() + " takes no quote, '\\', '$' or '`'");
        module.grub.push_back({variable.key(), text});
    }
}

static void read_boot(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    if (values.contains("plymouth")) {
        if (!values.at("plymouth").is_object()) invalid(where, "plymouth must be a table");
        module.plymouth = xdump::profile::read_string(values.at("plymouth"), "theme", where);
        if (!module.plymouth.empty() && (!xdump::safety::is_token(module.plymouth) || module.plymouth.find('/') != std::string::npos))
            invalid(where, "invalid plymouth theme: '" + module.plymouth + "'");
    }
    if (!values.contains("boot")) return;
    if (!values.at("boot").is_object()) invalid(where, "boot must be a table");
    module.bootOrder = xdump::profile::read_list(values.at("boot"), "order", where);
    for (const std::string& label: module.bootOrder)
        if (!single_line(label, 200)) invalid(where, "boot.order is a list of labels of the firmware entries");
}

static void read_pam(xdump::profile::Module& module, const x::app::Value& values, std::string_view where)
{
    for (const x::app::Value& table: read_tables(values, "pam", where)) {
        xdump::profile::PamEntry entry;

        entry.service = xdump::profile::read_string(table, "service", where);
        entry.control = xdump::profile::read_string(table, "control", where, "sufficient");
        entry.module = xdump::profile::read_string(table, "module", where);
        entry.arguments = xdump::profile::read_list(table, "arguments", where);
        if (!xdump::safety::is_token(entry.service) || entry.service.starts_with('.') || entry.service.find('/') != std::string::npos)
            invalid(where, "pam.service is a file of /etc/pam.d: '" + entry.service + "'");
        if (entry.control != "sufficient" && entry.control != "optional")
            invalid(where, "pam.control is sufficient or optional: the others can lock you out");
        if (!xdump::safety::is_pam_module(entry.module)) invalid(where, "pam.module refused: '" + entry.module + "'");
        for (const std::string& argument: entry.arguments)
            if (!xdump::safety::is_pam_argument(argument)) invalid(where, "invalid pam argument: '" + argument + "'");
        module.pam.push_back(std::move(entry));
    }
}

xdump::profile::Module xdump::profile::read_module(const std::filesystem::path& folder)
{
    xdump::profile::Module module;
    module.name = folder.filename().string();
    module.folder = folder;
    const std::string where = "modules/" + module.name + "/module.toml";

    if (!xdump::safety::is_identifier(module.name)) invalid(where, "module names are lower case letters, digits, '-' and '_'");

    x::app::Document document(folder / "module.toml", x::app::Format::Toml);
    if (!document.load()) invalid(where, "file not found");
    const x::app::Value& values = document.values();

    module.title = xdump::profile::read_string(values, "title", where, module.name);
    module.description = xdump::profile::read_string(values, "description", where);
    module.category = xdump::profile::read_string(values, "category", where, "Other");
    module.needs = xdump::profile::read_list(values, "needs", where);
    module.optional = xdump::profile::read_bool(values, "optional", where, false);
    module.when = xdump::profile::read_condition(values, where);
    module.names = xdump::profile::read_names(values, where);
    read_packages(module, values, where);
    if (values.contains("flatpak")) module.flatpaks = read_tokens(values.at("flatpak"), "apps", where);
    read_files(module, values, where);
    read_services(module, values, where);
    read_theme(module, values, where);
    read_settings(module, values, where);
    read_shortcuts(module, values, where);
    read_grub(module, values, where);
    read_boot(module, values, where);
    read_pam(module, values, where);

    std::error_code error;
    module.applyScript = std::filesystem::is_regular_file(folder / "apply.sh", error);
    module.revertScript = std::filesystem::is_regular_file(folder / "revert.sh", error);
    module.statusScript = std::filesystem::is_regular_file(folder / "status.sh", error);
    if (values.contains("script")) module.rootScript = xdump::profile::read_bool(values.at("script"), "root", where, false);
    return module;
}
