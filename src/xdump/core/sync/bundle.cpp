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
##  @file bundle.cpp

File Description:
##  A profile as one file: JSON holding every file of the folder in base64
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/profile/reader.hpp"
#include "xdump/core/safety/walk.hpp"
#include "xdump/core/sync/bundle.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/app/settings/access.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <set>

static constexpr std::string_view FORMAT = "xdump-bundle";
static constexpr std::size_t MAX_CONTENT = 32 * 1024 * 1024; // of the files, the bundle stays readable

// A file of a bundle, checked
struct Entry {
    std::filesystem::path path; // relative to the profile
    std::string content;
    bool executable = false;
};

_noreturn static void refuse(const std::filesystem::path& file, const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, file.string() + ": " + why);
}

// Every entry of the bundle, none of them able to leave the folder
static std::vector<Entry> read_entries(const std::filesystem::path& file)
{
    const std::optional<std::string> text = x::app::read_file(file);
    if (!text.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, file.string() + ": no such file");

    const x::app::Value bundle = x::app::Value::parse(*text, nullptr, false);
    if (!bundle.is_object() || xdump::profile::read_string(bundle, "format", file.string()) != FORMAT) refuse(file, "not a xdump bundle");
    if (!bundle.contains("version") || bundle.at("version") != 1) refuse(file, "version of bundle not known");
    if (!bundle.contains("files") || !bundle.at("files").is_array()) refuse(file, "no list of files");

    std::vector<Entry> entries;
    std::set<std::filesystem::path> paths;
    for (const x::app::Value& item: bundle.at("files")) {
        if (!item.is_object()) refuse(file, "a file is not a table");
        const std::filesystem::path path(xdump::profile::read_string(item, "path", file.string()));
        const std::optional<x::security::Bytes> content = x::security::from_base64(xdump::profile::read_string(item, "data", file.string()));

        const bool git = std::any_of(path.begin(), path.end(), [](const std::filesystem::path& part) {return part == ".git";});
        if (path.empty() || git || !xdump::safety::is_inside(path)) refuse(file, "path not allowed: '" + path.string() + "'");
        if (!content.has_value()) refuse(file, "content not readable: " + path.string());
        if (!paths.insert(path.lexically_normal()).second) refuse(file, "given twice: " + path.string());
        entries.push_back({path.lexically_normal(), *content, xdump::profile::read_bool(item, "executable", file.string(), false)});
    }
    // A file can't also be the folder of another one
    for (const std::filesystem::path& path: paths)
        for (std::filesystem::path parent = path.parent_path(); !parent.empty(); parent = parent.parent_path())
            if (paths.contains(parent)) refuse(file, "both a file and a folder: " + parent.string());
    if (!paths.contains("xdump.toml")) refuse(file, "no xdump.toml");
    return entries;
}

xdump::sync::Exported xdump::sync::export_bundle(const std::filesystem::path& folder, const std::filesystem::path& file)
{
    xdump::sync::Exported done;
    x::app::Value files = x::app::Value::array();
    std::error_code error;
    std::size_t total = 0;

    if (!std::filesystem::is_regular_file(folder / "xdump.toml", error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, folder.string() + ": not a profile (no xdump.toml)");
    const std::filesystem::path output = std::filesystem::weakly_canonical(file, error);

    for (const std::filesystem::path& relative: xdump::safety::folder_files(folder)) {
        const std::filesystem::path path = folder / relative;
        const std::string name = relative.generic_string();
        const std::string reason = xdump::safety::secret_path(relative);

        if (std::filesystem::is_symlink(path, error)) {done.findings.push_back({name, 0, "a link, not exported", true}); continue;}
        if (!reason.empty()) {done.findings.push_back({name, 0, reason, true}); continue;}
        if (std::filesystem::weakly_canonical(path, error) == output) continue;

        const std::optional<std::string> content = x::app::read_file(path, MAX_CONTENT);
        if (!content.has_value()) continue;
        const std::vector<xdump::safety::Finding> found = xdump::safety::scan_text(*content, name);
        done.findings.insert(done.findings.end(), found.begin(), found.end());
        if (xdump::safety::blocks(found)) continue;

        total += content->size();
        if (total > MAX_CONTENT)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, folder.string() + ": too large for one file");
        const std::filesystem::perms permissions = std::filesystem::status(path, error).permissions();
        const bool executable = (permissions & std::filesystem::perms::owner_exec) != std::filesystem::perms::none;
        files.push_back({{"path", name}, {"executable", executable}, {"data", x::security::to_base64(*content)}});
    }
    done.files = files.size();

    const x::app::Value bundle = {{"format", std::string(FORMAT)}, {"version", 1}, {"files", std::move(files)}};
    x::app::write_file(file, bundle.dump() + "\n");
    return done;
}

std::size_t xdump::sync::import_bundle(const std::filesystem::path& file, const std::filesystem::path& folder)
{
    std::error_code error;

    if (std::filesystem::exists(folder, error) && (!std::filesystem::is_directory(folder, error) || !std::filesystem::is_empty(folder, error)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, folder.string() + ": not an empty folder");
    const std::vector<Entry> entries = read_entries(file);

    for (const Entry& entry: entries) {
        x::app::write_file(folder / entry.path, entry.content, x::app::Access::Shared);
        if (!entry.executable) continue;
        std::filesystem::permissions(folder / entry.path,
            std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec | std::filesystem::perms::others_exec,
            std::filesystem::perm_options::add, error);
        if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, entry.path.string() + ": " + error.message());
    }
    return entries.size();
}
