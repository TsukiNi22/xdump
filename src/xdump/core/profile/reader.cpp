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

    std::error_code error;
    module.applyScript = std::filesystem::is_regular_file(folder / "apply.sh", error);
    module.revertScript = std::filesystem::is_regular_file(folder / "revert.sh", error);
    module.statusScript = std::filesystem::is_regular_file(folder / "status.sh", error);
    if (values.contains("script")) module.rootScript = xdump::profile::read_bool(values.at("script"), "root", where, false);
    return module;
}
