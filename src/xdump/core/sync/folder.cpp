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
##  @file folder.cpp

File Description:
##  Folder sync: the profile kept the same as another folder, from what the last sync left on both sides
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/safety/walk.hpp"
#include "xdump/core/sync/folder.hpp"
#include <x/app/settings/Document.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <optional>
#include <utility>
#include <string>
#include <map>
#include <set>

// <file, digest of its content>
using Hashes = std::map<std::string, std::string>;

static constexpr std::size_t MAX_CONTENT = 32 * 1024 * 1024; // of a file read to look for secrets

_noreturn static void refuse(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, why);
}

static void check_error(const std::error_code& error, const std::filesystem::path& file)
{
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, file.string() + ": " + error.message());
}

// The remote one may be missing or empty (first push), never a folder of something else
static void check_folders(const xdump::sync::FolderPair& pair, const xdump::sync::Direction direction)
{
    std::error_code error;

    if (xdump::safety::is_under(pair.remote, pair.local) || xdump::safety::is_under(pair.local, pair.remote))
        refuse(pair.remote.string() + ": the profile and its copy can't be inside one another");
    if (std::filesystem::is_regular_file(pair.remote / "xdump.toml", error)) return;
    if (direction == xdump::sync::Direction::Pull) refuse(pair.remote.string() + ": no profile to pull (no xdump.toml)");
    if (std::filesystem::exists(pair.remote, error) && (!std::filesystem::is_directory(pair.remote, error) || !std::filesystem::is_empty(pair.remote, error)))
        refuse(pair.remote.string() + ": neither empty nor a profile, nothing is written there");
}

// Files of one side, links and secrets told in `left` instead
static Hashes read_side(const std::filesystem::path& folder, std::map<std::string, std::string>& left)
{
    Hashes hashes;
    std::error_code error;

    if (!std::filesystem::is_directory(folder, error)) return hashes;
    for (const std::filesystem::path& relative: xdump::safety::folder_files(folder)) {
        const std::filesystem::path path = folder / relative;
        const std::string name = relative.generic_string();
        const std::string reason = xdump::safety::secret_path(relative);

        if (name.ends_with(".xdump-tmp")) continue;
        if (std::filesystem::is_symlink(path, error)) left[name] = "a link, not synced";
        else if (!reason.empty()) left[name] = reason;
        else hashes[name] = x::security::to_hex(x::security::sha256_file(path));
    }
    return hashes;
}

static std::filesystem::path base_file(const xdump::sync::FolderPair& pair)
{
    const std::string key = pair.local.lexically_normal().string() + "\n" + pair.remote.lexically_normal().string();

    return pair.state / "sync" / (x::security::to_hex(x::security::sha256(key)) + ".json");
}

static Hashes read_base(const xdump::sync::FolderPair& pair)
{
    x::app::Document document(base_file(pair), x::app::Format::Json);
    Hashes base;

    if (!document.load()) return base;
    const x::app::Value files = document.values().value("files", x::app::Value::object());
    for (auto it = files.begin(); it != files.end(); ++it)
        if (it.value().is_string()) base[it.key()] = it.value().get<std::string>();
    return base;
}

static std::string digest_of(const Hashes& hashes, const std::string& name)
{
    const Hashes::const_iterator it = hashes.find(name);

    return it == hashes.end() ? std::string() : it->second;
}

xdump::sync::FolderReview xdump::sync::review_folder(const xdump::sync::FolderPair& pair, const xdump::sync::Direction direction,
    const xdump::sync::Keep keep)
{
    check_folders(pair, direction);

    const bool push = direction == xdump::sync::Direction::Push;
    const xdump::sync::Keep winner = push ? xdump::sync::Keep::Local : xdump::sync::Keep::Remote;
    std::map<std::string, std::string> left;
    const Hashes local = read_side(pair.local, left);
    const Hashes remote = read_side(pair.remote, left);
    std::error_code error;
    // Nothing on the other side (first push, emptied folder): what was there before says nothing
    const Hashes base = std::filesystem::is_regular_file(pair.remote / "xdump.toml", error) ? read_base(pair) : Hashes();
    xdump::sync::FolderReview review;
    std::set<std::string> names;

    review.direction = direction;
    for (const Hashes* side: {&local, &remote, &base})
        for (const auto &[name, _]: *side)
            (void)names.insert(name);
    for (const auto &[name, reason]: left) {
        review.findings.push_back({name, 0, reason, true});
        (void)names.erase(name);
    }

    for (const std::string& name: names) {
        const std::string here = digest_of(local, name);
        const std::string there = digest_of(remote, name);
        const std::string before = digest_of(base, name);
        if (here == there) continue;

        const bool changedHere = here != before;
        const bool changedThere = there != before;
        const bool conflict = changedHere && changedThere;
        if (conflict && keep == xdump::sync::Keep::Neither) {review.conflicts.emplace_back(name); continue;}
        if (conflict && keep != winner) {review.kept.emplace_back(name); continue;}
        if (!conflict && changedHere != push) {++review.waiting; continue;}

        const bool removal = (push ? here : there).empty();
        if (push && !removal) {
            const std::optional<std::string> content = x::app::read_file(pair.local / name, MAX_CONTENT);
            const std::vector<xdump::safety::Finding> found = xdump::safety::scan_text(content.value_or(""), name);
            review.findings.insert(review.findings.end(), found.begin(), found.end());
            if (xdump::safety::blocks(found)) continue;
        }
        review.changes.push_back({name, removal});
    }
    return review;
}

// A folder of `relative` being a link would lead the writing out of `root`
static void check_parents(const std::filesystem::path& root, const std::filesystem::path& relative)
{
    std::filesystem::path path = root;
    std::error_code error;

    for (const std::filesystem::path& part: relative.parent_path()) {
        path /= part;
        if (std::filesystem::is_symlink(path, error))
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, path.string() + ": a link, not written through");
    }
}

// Atomic: the file is either the old or the new one, with the permissions of the source
static void copy_over(const std::filesystem::path& source, const std::filesystem::path& target)
{
    const std::filesystem::path temporary = target.string() + ".xdump-tmp";
    std::error_code error;

    (void)std::filesystem::create_directories(target.parent_path(), error);
    check_error(error, target);
    (void)std::filesystem::remove(temporary, error);
    (void)std::filesystem::copy_file(source, temporary, error);
    check_error(error, temporary);
    std::filesystem::rename(temporary, target, error);
    check_error(error, target);
}

// The folders emptied by the removal go with it
static void remove_file(const std::filesystem::path& root, const std::filesystem::path& relative)
{
    std::error_code error;

    (void)std::filesystem::remove(root / relative, error);
    check_error(error, root / relative);
    for (std::filesystem::path parent = relative.parent_path(); !parent.empty(); parent = parent.parent_path())
        if (!std::filesystem::is_empty(root / parent, error) || !std::filesystem::remove(root / parent, error)) break;
}

// The base of what is now the same on both sides, the old one kept for the rest
static void write_base(const xdump::sync::FolderPair& pair, const xdump::sync::FolderReview& review)
{
    std::map<std::string, std::string> left;
    const Hashes local = read_side(pair.local, left);
    const Hashes remote = read_side(pair.remote, left);
    const Hashes before = read_base(pair);
    Hashes after;

    for (const Hashes* side: {&local, &remote, &before}) {
        for (const auto &[name, _]: *side) {
            const std::string here = digest_of(local, name);
            if (here == digest_of(remote, name)) {
                if (!here.empty()) after[name] = here;
            } else if (before.contains(name))
                after[name] = before.at(name);
        }
    }
    // Recorded as seen: the side that won now counts as the only one changed
    const Hashes& source = review.direction == xdump::sync::Direction::Push ? local : remote;
    for (const std::filesystem::path& file: review.kept)
        after[file.generic_string()] = digest_of(source, file.generic_string());

    x::app::Value files = x::app::Value::object();
    for (const auto &[name, digest]: after)
        files[name] = digest;
    x::app::Document document(base_file(pair), x::app::Format::Json);
    (void)document.load();
    document.values()["files"] = std::move(files);
    document.save();
}

std::size_t xdump::sync::apply_folder(const xdump::sync::FolderPair& pair, const xdump::sync::FolderReview& review)
{
    if (!review.conflicts.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "files changed on both sides: choose the side to keep");

    const bool push = review.direction == xdump::sync::Direction::Push;
    const std::filesystem::path& source = push ? pair.local : pair.remote;
    const std::filesystem::path& destination = push ? pair.remote : pair.local;
    const std::filesystem::path replaced = pair.state / "sync" / "replaced";
    std::error_code error;

    (void)std::filesystem::remove_all(replaced, error);
    for (const xdump::sync::Change& change: review.changes) {
        if (!xdump::safety::is_inside(change.file)) refuse(change.file.string() + ": out of the folder");
        check_parents(destination, change.file);
        if (std::filesystem::is_regular_file(std::filesystem::symlink_status(destination / change.file, error)))
            copy_over(destination / change.file, replaced / change.file);
        if (change.removal) remove_file(destination, change.file);
        else copy_over(source / change.file, destination / change.file);
    }
    write_base(pair, review);
    return review.changes.size();
}
