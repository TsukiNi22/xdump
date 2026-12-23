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
##  @file Files.cpp

File Description:
##  Files of the profile put in place, after a backup of what was there; the revert restores it
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Files.hpp"
#include "xdump/core/safety/diff.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <optional>

static bool exists(const std::filesystem::path& path)
{
    std::error_code error;
    const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);

    return !error && std::filesystem::exists(status);
}

// Content of a file for a difference, empty when unreadable
static std::string content(const std::filesystem::path& file)
{
    try {return x::app::read_file(file, 1024 * 1024).value_or("");}
    catch (const std::exception&) {return "";}
}

std::string xdump::action::file_mark(const std::filesystem::path& path)
{
    std::error_code error;
    const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);

    if (error || !std::filesystem::exists(status)) return "";
    if (std::filesystem::is_symlink(status)) return "link:" + std::filesystem::read_symlink(path, error).string();
    if (std::filesystem::is_directory(status)) return "folder";
    try {return x::security::to_hex(x::security::sha256_file(path));}
    catch (const std::exception&) {return "unreadable";}
}

// What the placement leaves at its target
static std::string wanted_mark(const xdump::action::Placement& placement)
{
    if (placement.link) return "link:" + placement.source.string();
    return xdump::action::file_mark(placement.source);
}

std::vector<xdump::action::Placement> xdump::action::placements(const xdump::plan::Context& context, const xdump::profile::Module& module,
    std::vector<std::string>* missing)
{
    std::vector<xdump::action::Placement> list;
    std::error_code error;

    for (const xdump::profile::FileEntry& entry: module.files) {
        xdump::action::Placement placement;
        placement.source = context.profile.folder() / entry.source;
        placement.target = xdump::plan::target_path(context, entry.target);
        placement.declared = entry.target;
        placement.root = xdump::plan::needs_root_path(context, placement.target);
        // A file of the user linked into a system folder could be changed without password
        placement.link = entry.mode == xdump::profile::FileMode::Link && !placement.root;

        if (!std::filesystem::exists(placement.source, error)) {
            if (missing) missing->push_back(entry.source);
        } else if (placement.link || !std::filesystem::is_directory(placement.source, error))
            list.push_back(std::move(placement));
        else {
            std::vector<std::filesystem::path> files;
            for (const std::filesystem::directory_entry& file: std::filesystem::recursive_directory_iterator(placement.source))
                if (file.is_regular_file()) files.push_back(file.path());
            std::sort(files.begin(), files.end());
            for (const std::filesystem::path& file: files) {
                const std::filesystem::path relative = file.lexically_relative(placement.source);
                list.push_back({file, placement.target / relative, entry.target + "/" + relative.string(), false, placement.root});
            }
        }
    }
    return list;
}

void xdump::action::Files::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    std::vector<std::string> missing;

    for (const xdump::action::Placement& placement: xdump::action::placements(context, module, &missing)) {
        ++tally.total;
        if (xdump::action::file_mark(placement.target) == wanted_mark(placement)) ++tally.set;
    }
    tally.total += missing.size();
}

// Copy of what is at `file` into `backup`, as root when the file is a system one
static void backup_steps(const std::string& module, const std::filesystem::path& file, const std::filesystem::path& backup,
    const bool root, xdump::plan::Plan& plan)
{
    xdump::plan::Step step;
    step.module = module;
    step.title = "back up " + file.string();
    step.root = root;

    if (!root) {
        step.operation = xdump::plan::Operation::Copy;
        step.source = file;
        step.target = backup;
    } else {
        xdump::plan::Step folder = step;
        folder.title = "make the backup folder of " + file.string();
        folder.command = {"mkdir", "-p", "--", backup.parent_path().string()};
        plan.steps.push_back(std::move(folder));
        step.command = {"cp", "-a", "--", file.string(), backup.string()};
    }
    plan.steps.push_back(std::move(step));
}

static std::filesystem::path backup_path(const xdump::plan::Context& context, const std::string& module,
    const std::filesystem::path& file, const bool root)
{
    const std::filesystem::path folder = root ? context.systemRoot / "var/lib/xdump/backup" : context.state / "backup";

    return folder / context.run / module / file.relative_path();
}

static xdump::plan::Step write_step(const std::string& module, const xdump::action::Placement& placement)
{
    xdump::plan::Step step;
    step.module = module;
    step.root = placement.root;
    step.title = (placement.link ? "link " : "write ") + placement.declared;

    if (placement.root) {
        const bool executable = (std::filesystem::status(placement.source).permissions() & std::filesystem::perms::owner_exec) != std::filesystem::perms::none;
        step.command = {"install", "-D", "-m", executable ? "0755" : "0644", "--", placement.source.string(), placement.target.string()};
    } else {
        step.operation = placement.link ? xdump::plan::Operation::Link : xdump::plan::Operation::Copy;
        step.source = placement.source;
        step.target = placement.target;
    }
    return step;
}

void xdump::action::Files::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    std::vector<std::string> missing;

    for (const xdump::action::Placement& placement: xdump::action::placements(context, module, &missing)) {
        const std::string before = xdump::action::file_mark(placement.target);
        const std::string after = wanted_mark(placement);

        if (before == after) continue;
        if (before == "folder") {
            plan.notices.push_back(module.name + ": " + placement.declared + " is a folder, never replaced: skipped");
            continue;
        }

        const bool existed = !before.empty();
        const std::filesystem::path backup = backup_path(context, module.name, placement.target, placement.root);
        if (existed) backup_steps(module.name, placement.target, backup, placement.root, plan);

        xdump::plan::Step step = write_step(module.name, placement);
        if (!before.starts_with("link:")) step.detail = xdump::safety::line_diff(content(placement.target), content(placement.source));
        step.record = {
            {"kind", "file"}, {"target", placement.target.string()}, {"existed", existed},
            {"backup", existed ? backup.string() : ""}, {"root", placement.root}, {"written", after},
        };
        if (const std::optional<xdump::safety::Risk> risk = xdump::safety::path_risk(placement.declared)) plan.risks.insert(*risk);
        plan.steps.push_back(std::move(step));
    }
    for (const std::string& source: missing)
        plan.notices.push_back(module.name + ": file missing from the profile: " + source);
}

void xdump::action::Files::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::filesystem::path target = record.value("target", "");
    const std::filesystem::path backup = record.value("backup", "");
    const bool existed = record.value("existed", false);
    const bool root = record.value("root", false);
    const std::string now = xdump::action::file_mark(target);

    if (target.empty() || now == "folder" || (!existed && now.empty())) {
        xdump::action::forget_record(module, target.string() + " left as it is", index, plan);
        return;
    }
    if (existed && !exists(backup)) {
        plan.notices.push_back(module.name + ": backup lost, " + target.string() + " can't be restored: " + backup.string());
        return;
    }
    // Changed since the apply: kept aside before being replaced
    if (!now.empty() && now != record.value("written", "")) {
        const std::filesystem::path aside = backup_path(context, module.name, target, root);
        backup_steps(module.name, target, aside, root, plan);
        plan.notices.push_back(module.name + ": " + target.string() + " changed since the apply, kept in " + aside.string());
    }

    xdump::plan::Step step;
    step.module = module.name;
    step.root = root;
    step.consumes = index;
    step.title = (existed ? "restore " : "remove ") + target.string();
    if (existed && root) step.command = {"cp", "-a", "--remove-destination", "--", backup.string(), target.string()};
    else if (existed) {
        step.operation = xdump::plan::Operation::Copy;
        step.source = backup;
        step.target = target;
    } else if (root) step.command = {"rm", "-f", "--", target.string()};
    else {
        step.operation = xdump::plan::Operation::Remove;
        step.target = target;
    }
    if (const std::optional<xdump::safety::Risk> risk = xdump::safety::path_risk(target.lexically_relative(context.systemRoot).string().insert(0, "/")))
        plan.risks.insert(*risk);
    plan.steps.push_back(std::move(step));
}
