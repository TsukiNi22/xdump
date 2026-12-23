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
##  @file editor.cpp

File Description:
##  Writing of module.toml and of the module list, with their rollback
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/profile/Profile.hpp"
#include "xdump/core/safety/secrets.hpp"
#include "xdump/core/profile/editor.hpp"
#include "xdump/core/profile/reader.hpp"
#include "xdump/core/safety/walk.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

_noreturn static void refused(const utils::exception::InternalCode code, const std::string& message)
{
    throw utils::exception::ErrorException(code, message);
}

_noreturn static void write_failed(const std::filesystem::path& path, const std::error_code& error)
{
    refused(utils::exception::InternalCode::Write, path.string() + ": " + error.message());
}

static std::filesystem::path module_folder(const std::filesystem::path& profile, const std::string& name)
{
    if (!xdump::safety::is_identifier(name))
        refused(utils::exception::InternalCode::InvalidArgument, "module names are lower case letters, digits, '-' and '_'");
    return profile / "modules" / name;
}

// The empty ones take their key out of the file
static void put_string(x::app::Value& table, const char* key, const std::string& text)
{
    if (text.empty()) (void)table.erase(key);
    else table[key] = text;
}

static void put_list(x::app::Value& table, const char* key, const std::vector<std::string>& list)
{
    if (list.empty()) (void)table.erase(key);
    else table[key] = list;
}

static void put_packages(x::app::Value& values, const xdump::profile::Module& module)
{
    x::app::Value packages = x::app::Value::object();

    if (module.familyPackages.empty()) {
        put_list(values, "packages", module.packages);
        return;
    }
    if (!module.packages.empty()) packages["all"] = module.packages;
    for (const auto &[family, list]: module.familyPackages)
        if (!list.empty()) packages[family] = list;
    values["packages"] = packages;
}

static void put_condition(x::app::Value& values, const xdump::profile::Condition& condition)
{
    x::app::Value when = x::app::Value::object();

    if (!condition.families.empty()) when["family"] = condition.families;
    if (!condition.desktops.empty()) when["desktop"] = condition.desktops;
    if (when.empty()) (void)values.erase("when");
    else values["when"] = when;
}

static void put_flatpaks(x::app::Value& values, const std::vector<std::string>& apps)
{
    if (!apps.empty()) {
        values["flatpak"]["apps"] = apps;
        return;
    }
    if (!values.contains("flatpak") || !values.at("flatpak").is_object()) return;
    (void)values["flatpak"].erase("apps");
    if (values["flatpak"].empty()) (void)values.erase("flatpak");
}

static void put_entries(x::app::Value& values, const xdump::profile::Module& module)
{
    x::app::Value files = x::app::Value::array();
    x::app::Value services = x::app::Value::array();

    for (const xdump::profile::FileEntry& entry: module.files) {
        x::app::Value table = {{"source", entry.source}, {"target", entry.target}};
        if (entry.mode == xdump::profile::FileMode::Link) table["mode"] = "link";
        files.push_back(table);
    }
    for (const xdump::profile::ServiceEntry& entry: module.services)
        services.push_back({{"name", entry.name}, {"scope", entry.user ? "user" : "system"}});

    if (files.empty()) (void)values.erase("files");
    else values["files"] = files;
    if (services.empty()) (void)values.erase("services");
    else values["services"] = services;
}

static void put_theme(x::app::Value& values, const xdump::profile::Theme& theme)
{
    const std::pair<const char*, const std::string*> names[] = {{"color-scheme", &theme.colorScheme},
        {"gtk", &theme.gtk}, {"icons", &theme.icons}, {"cursor", &theme.cursor}};
    x::app::Value table = x::app::Value::object();

    for (const auto &[key, name]: names)
        put_string(table, key, *name);
    if (table.empty()) (void)values.erase("theme");
    else values["theme"] = table;
}

static void put_desktop(x::app::Value& values, const xdump::profile::Module& module)
{
    x::app::Value settings = x::app::Value::array();
    x::app::Value shortcuts = x::app::Value::array();

    for (const xdump::profile::SettingEntry& entry: module.settings) {
        if (entry.schema.empty()) settings.push_back({{"dconf", entry.key}, {"value", entry.value}});
        else settings.push_back({{"schema", entry.schema}, {"key", entry.key}, {"value", entry.value}});
    }
    for (const xdump::profile::ShortcutEntry& entry: module.shortcuts)
        shortcuts.push_back({{"name", entry.name}, {"binding", entry.binding}, {"command", entry.command}});

    if (settings.empty()) (void)values.erase("settings");
    else values["settings"] = settings;
    if (shortcuts.empty()) (void)values.erase("shortcuts");
    else values["shortcuts"] = shortcuts;
}

// Throws when the profile can no longer be loaded
static void check_profile(const std::filesystem::path& folder)
{
    xdump::profile::Profile profile;

    profile.load(folder);
}

void xdump::profile::save_module(const std::filesystem::path& profile, const xdump::profile::Module& module)
{
    const std::filesystem::path file = module_folder(profile, module.name) / "module.toml";
    const std::optional<std::string> previous = x::app::read_file(file);
    x::app::Document document(file, x::app::Format::Toml);

    if (!document.load()) refused(utils::exception::InternalCode::Read, "no such module: " + module.name);

    x::app::Value& values = document.values();

    put_string(values, "title", module.title);
    put_string(values, "description", module.description);
    put_string(values, "category", module.category);
    put_list(values, "needs", module.needs);
    if (module.optional) values["optional"] = true;
    else (void)values.erase("optional");
    put_condition(values, module.when);
    put_packages(values, module);
    put_flatpaks(values, module.flatpaks);
    put_entries(values, module);
    put_theme(values, module.theme);
    put_desktop(values, module);
    document.save();

    try {
        check_profile(profile);
    } catch (const utils::exception::IException&) {
        if (previous.has_value()) x::app::write_file(file, *previous, x::app::Access::Private);
        throw;
    }
}

void xdump::profile::create_module(const std::filesystem::path& profile, const std::string& name)
{
    const std::filesystem::path folder = module_folder(profile, name);
    const std::optional<std::string> previous = x::app::read_file(profile / "xdump.toml");
    x::app::Document document(profile / "xdump.toml", x::app::Format::Toml);
    std::error_code error;

    if (!document.load() || !previous.has_value())
        refused(utils::exception::InternalCode::Read, "no profile here: " + profile.string());
    if (std::filesystem::exists(folder, error))
        refused(utils::exception::InternalCode::InvalidArgument, "the module is already there: " + name);

    std::vector<std::string> modules = xdump::profile::read_list(document.values(), "modules", "xdump.toml");

    x::app::write_file(folder / "module.toml", "title = \"" + name + "\"\ncategory = \"Other\"\n", x::app::Access::Private);
    modules.push_back(name);
    document.values()["modules"] = modules;
    document.save();

    try {
        check_profile(profile);
    } catch (const utils::exception::IException&) {
        x::app::write_file(profile / "xdump.toml", *previous, x::app::Access::Private);
        (void)std::filesystem::remove_all(folder, error); // made above
        throw;
    }
}

// <kept>/<name>, then <name>.1, <name>.2: what was kept before stays
static std::filesystem::path free_name(const std::filesystem::path& kept, const std::string& name)
{
    std::filesystem::path path = kept / name;
    std::error_code error;

    for (std::size_t i = 1; std::filesystem::exists(path, error); ++i)
        path = kept / (name + "." + std::to_string(i));
    return path;
}

static void move_folder(const std::filesystem::path& from, const std::filesystem::path& to)
{
    std::error_code error;

    std::filesystem::rename(from, to, error);
    if (!error) return;

    // Another file system: copied, then removed
    std::filesystem::copy(from, to, std::filesystem::copy_options::recursive | std::filesystem::copy_options::copy_symlinks, error);
    if (error) write_failed(to, error);
    (void)std::filesystem::remove_all(from, error);
    if (error) write_failed(from, error);
}

void xdump::profile::remove_module(const std::filesystem::path& profile, const std::string& name, const std::filesystem::path& kept)
{
    const std::filesystem::path folder = module_folder(profile, name);
    xdump::profile::Profile loaded;

    loaded.load(profile);
    if (loaded.find(name) == nullptr)
        refused(utils::exception::InternalCode::InvalidArgument, "no such module: " + name);
    for (const xdump::profile::Module& module: loaded.modules())
        if (std::find(module.needs.begin(), module.needs.end(), name) != module.needs.end())
            refused(utils::exception::InternalCode::InvalidAction, "the module " + module.name + " needs " + name);

    x::app::Document document(profile / "xdump.toml", x::app::Format::Toml);

    if (!document.load()) refused(utils::exception::InternalCode::Read, "no profile here: " + profile.string());

    x::app::Value& values = document.values();
    std::vector<std::string> modules = xdump::profile::read_list(values, "modules", "xdump.toml");

    (void)std::erase(modules, name);
    values["modules"] = modules;
    if (values.contains("when") && values.at("when").is_object()) {
        (void)values["when"].erase(name);
        if (values["when"].empty()) (void)values.erase("when");
    }

    x::app::make_private_folder(kept);
    move_folder(folder, free_name(kept, name));
    document.save();
}

// The content that would go into the profile, scanned
static void check_secrets(const std::filesystem::path& file, const std::filesystem::path& relative)
{
    std::vector<xdump::safety::Finding> findings;
    std::error_code error;

    if (!xdump::safety::secret_path(relative).empty())
        refused(utils::exception::InternalCode::InvalidArgument,
            relative.string() + ": " + xdump::safety::secret_path(relative));
    if (std::filesystem::is_directory(file, error)) {
        findings = xdump::safety::scan_folder(file);
    } else {
        const std::optional<std::string> content = x::app::read_file(file);
        if (content.has_value()) findings = xdump::safety::scan_text(*content, relative.string());
    }
    for (const xdump::safety::Finding& finding: findings)
        if (finding.blocking)
            refused(utils::exception::InternalCode::InvalidArgument, xdump::safety::finding_line(finding));
}

// Regular files only: the links of a folder stay out of a profile
static void copy_content(const std::filesystem::path& from, const std::filesystem::path& to)
{
    std::vector<std::filesystem::path> files = {{}};
    std::error_code error;

    if (std::filesystem::is_directory(from, error)) files = xdump::safety::folder_files(from);
    for (const std::filesystem::path& file: files) {
        const std::filesystem::path source = file.empty() ? from : from / file;
        const std::filesystem::path target = file.empty() ? to : to / file;

        if (std::filesystem::is_symlink(source, error) && !file.empty()) continue;
        const std::optional<std::string> content = x::app::read_file(source);
        if (content.has_value()) x::app::write_file(target, *content, x::app::Access::Private);
    }
}

xdump::profile::FileEntry xdump::profile::add_file(const std::filesystem::path& profile, const std::string& module,
    const std::filesystem::path& file, const std::filesystem::path& home)
{
    const std::filesystem::path full = std::filesystem::absolute(file).lexically_normal();
    const std::filesystem::path relative = full.lexically_relative(home.lexically_normal());
    std::error_code error;

    (void)module_folder(profile, module); // checks the name
    if (!xdump::safety::is_inside(relative) || relative == "." || !xdump::safety::is_under(full, home))
        refused(utils::exception::InternalCode::InvalidArgument, "only a file of your home can be added: " + file.string());
    if (!std::filesystem::exists(full, error))
        refused(utils::exception::InternalCode::InvalidArgument, "no such file: " + full.string());
    check_secrets(full, relative);

    std::string name = relative.filename().string();

    if (name.size() > 1 && name.front() == '.') name.erase(0, 1);

    const std::filesystem::path source = std::filesystem::path("files") / module / name;

    if (std::filesystem::exists(profile / source, error))
        refused(utils::exception::InternalCode::InvalidArgument, "already in the profile: " + source.string());
    copy_content(full, profile / source);
    return {source.generic_string(), "~/" + relative.generic_string(), xdump::profile::FileMode::Copy};
}
