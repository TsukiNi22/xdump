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
##  @file capture.cpp

File Description:
##  A profile from the current machine: reads only, secrets left out
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/capture/capture.hpp"
#include "xdump/core/safety/secrets.hpp"
#include "xdump/core/capture/gnome.hpp"
#include "xdump/core/safety/walk.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <optional>
#include <utility>
#include <array>

// The dotfiles looked for in the home, files and folders
static constexpr std::array<std::string_view, 24> DOTFILES = {".zshrc", ".zprofile", ".bashrc", ".bash_aliases", ".profile", ".inputrc",
    ".gitconfig", ".config/git/config", ".config/git/ignore", ".tmux.conf", ".config/tmux/tmux.conf", ".vimrc", ".config/nvim",
    ".config/fish/config.fish", ".config/starship.toml", ".config/fastfetch/config.jsonc", ".config/kitty/kitty.conf",
    ".config/alacritty/alacritty.toml", ".config/ghostty/config", ".config/foot/foot.ini", ".config/Code/User/settings.json",
    ".config/Code/User/keybindings.json", ".config/mimeapps.list", ".editorconfig"};

static constexpr std::size_t MAX_FILE = 1024 * 1024;
static constexpr std::size_t MAX_FILES = 500; // of one folder

static void write_toml(const std::filesystem::path& file, x::app::Value values)
{
    x::app::Document document(file, x::app::Format::Toml);

    document.values() = std::move(values);
    document.save();
}

// Lines of a command that only reads, the ones usable as a name in a module
static std::vector<std::string> listed(xdump::host::IHost& host, const std::vector<std::string>& command,
    const std::string& what, xdump::capture::Result& result)
{
    const x::app::CommandResult answer = host.query(command);
    std::vector<std::string> names;

    if (answer.code != 0 || answer.truncated) {
        result.notes.push_back(what + ": not listed, " + command.front() + " failed");
        return names;
    }
    for (const std::string& line: xdump::platform::split_lines(answer.output)) {
        const std::string name = line.substr(0, line.find_first_of(" \t"));
        if (xdump::safety::is_token(name)) names.push_back(name);
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return names;
}

// Copies a file of the home under files/ of the profile, unless it is taken for a secret
static bool take_file(const std::filesystem::path& folder, const std::filesystem::path& home,
    const std::filesystem::path& relative, xdump::capture::Result& result)
{
    const std::string shown = "~/" + relative.generic_string();
    std::error_code error;

    // A link to a key is a key
    const std::filesystem::path real = std::filesystem::weakly_canonical(home / relative, error);
    std::string reason = xdump::safety::secret_path(relative);
    if (reason.empty()) reason = xdump::safety::secret_path(real.lexically_relative(std::filesystem::weakly_canonical(home, error)));
    if (!reason.empty()) {result.notes.push_back(shown + ": left out, " + reason); return false;}
    if (std::filesystem::file_size(home / relative, error) > MAX_FILE || error) {
        result.notes.push_back(shown + ": left out, too large or unreadable");
        return false;
    }

    std::optional<std::string> content;
    try {
        content = x::app::read_file(home / relative, MAX_FILE);
    } catch (const utils::exception::IException& e) {
        result.notes.push_back(shown + ": left out, " + e.info());
    }
    if (!content.has_value()) return false;
    const std::vector<xdump::safety::Finding> findings = xdump::safety::scan_text(*content, shown);
    for (const xdump::safety::Finding& finding: findings)
        result.notes.push_back(xdump::safety::finding_line(finding) + (finding.blocking ? ", left out" : ", kept: check it"));
    if (xdump::safety::blocks(findings)) return false;

    x::app::write_file(folder / "files" / relative, *content, x::app::Access::Shared);
    const std::filesystem::perms permissions = std::filesystem::status(home / relative, error).permissions();
    if ((permissions & std::filesystem::perms::owner_exec) != std::filesystem::perms::none)
        std::filesystem::permissions(folder / "files" / relative, std::filesystem::perms::owner_exec,
            std::filesystem::perm_options::add, error);
    ++result.files;
    return true;
}

// A file or a folder of the home, true when something of it is in the profile
static bool take(const std::filesystem::path& folder, const std::filesystem::path& home,
    const std::filesystem::path& relative, xdump::capture::Result& result)
{
    std::error_code error;

    if (std::filesystem::is_regular_file(home / relative, error)) return take_file(folder, home, relative, result);
    if (!std::filesystem::is_directory(home / relative, error)) return false;

    std::vector<std::filesystem::path> files;
    try {
        files = xdump::safety::folder_files(home / relative);
    } catch (const utils::exception::IException& e) {
        result.notes.push_back("~/" + relative.generic_string() + ": left out, " + e.info());
    }
    if (files.size() > MAX_FILES) {
        result.notes.push_back("~/" + relative.generic_string() + ": left out, more than " + std::to_string(MAX_FILES) + " files");
        return false;
    }
    bool taken = false;
    for (const std::filesystem::path& file: files)
        if (std::filesystem::is_regular_file(home / relative / file, error))
            taken = take_file(folder, home, relative / file, result) || taken;
    return taken;
}

// The [[files]] of the dotfiles module
static x::app::Value take_dotfiles(const std::filesystem::path& folder, const xdump::capture::Options& options,
    xdump::capture::Result& result)
{
    std::vector<std::filesystem::path> wanted(DOTFILES.begin(), DOTFILES.end());
    x::app::Value entries = x::app::Value::array();
    std::error_code error;

    for (const std::filesystem::path& added: options.added) {
        const std::filesystem::path relative = added.lexically_normal().lexically_relative(options.home.lexically_normal());
        const bool inside = !relative.empty() && relative != "." && xdump::safety::is_inside(relative);
        if (!inside) result.notes.push_back(added.string() + ": left out, not in the home");
        else if (!std::filesystem::exists(options.home / relative, error)) result.notes.push_back(added.string() + ": no such file");
        else if (std::ranges::find(wanted, relative) == wanted.end()) wanted.push_back(relative);
    }
    for (const std::filesystem::path& relative: wanted) {
        const std::filesystem::path path = relative.has_filename() ? relative : relative.parent_path(); // "folder/"
        if (!take(folder, options.home, path, result)) continue;
        entries.push_back({{"source", "files/" + path.generic_string()}, {"target", "~/" + path.generic_string()}, {"mode", "copy"}});
    }
    return entries;
}

static x::app::Value captured_module(const std::string& title, const std::string& category)
{
    return {{"title", title}, {"category", category}, {"description", "Captured from a machine"}};
}

xdump::capture::Result xdump::capture::capture_profile(xdump::host::IHost& host, const xdump::platform::IFamily& family,
    const std::filesystem::path& folder, const xdump::capture::Options& options)
{
    xdump::capture::Result result;
    x::app::Value modules = x::app::Value::array();
    std::error_code error;

    if (std::filesystem::exists(folder, error) && (!std::filesystem::is_directory(folder, error) || !std::filesystem::is_empty(folder, error)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, folder.string() + ": not an empty folder");

    const std::vector<std::string> packages = listed(host, family.userInstalledCommand(), "packages", result);
    if (!packages.empty()) {
        x::app::Value module = captured_module("Packages", "Packages");
        module["packages"][std::string(family.name())] = packages;
        write_toml(folder / "modules" / "packages" / "module.toml", std::move(module));
        modules.push_back("packages");
        result.packages = packages.size();
    }

    const std::vector<std::string> flatpaks = listed(host, {"flatpak", "list", "--app", "--columns=application"}, "flatpaks", result);
    if (!flatpaks.empty()) {
        x::app::Value module = captured_module("Applications", "Apps");
        module["flatpak"]["apps"] = flatpaks;
        write_toml(folder / "modules" / "apps" / "module.toml", std::move(module));
        modules.push_back("apps");
        result.flatpaks = flatpaks.size();
    }

    x::app::Value entries = take_dotfiles(folder, options, result);
    if (!entries.empty()) {
        x::app::Value module = captured_module("Dotfiles", "Dotfiles");
        module["files"] = std::move(entries);
        write_toml(folder / "modules" / "dotfiles" / "module.toml", std::move(module));
        modules.push_back("dotfiles");
    }

    const std::vector<std::string> units = listed(host,
        {"systemctl", "--user", "list-unit-files", "--state=enabled", "--no-legend", "--no-pager"}, "services", result);
    x::app::Value services = x::app::Value::array();
    for (const std::string& unit: units)
        if (unit.ends_with(".service") || unit.ends_with(".socket") || unit.ends_with(".timer"))
            services.push_back({{"name", unit}, {"scope", "user"}});
    if (!services.empty()) {
        x::app::Value module = captured_module("Services", "Services");
        result.services = services.size();
        module["services"] = std::move(services);
        write_toml(folder / "modules" / "services" / "module.toml", std::move(module));
        modules.push_back("services");
    }

    x::app::Value desktop = xdump::capture::capture_desktop(host, result);
    if (!desktop.empty()) {
        desktop.update(captured_module("Desktop", "Desktop"));
        desktop["when"]["desktop"] = x::app::Value::array({"gnome"});
        write_toml(folder / "modules" / "desktop" / "module.toml", std::move(desktop));
        modules.push_back("desktop");
    }

    const std::string name = folder.filename().string();
    write_toml(folder / "xdump.toml", {{"name", xdump::safety::is_identifier(name) ? name : "captured"}, {"modules", std::move(modules)}});
    return result;
}
