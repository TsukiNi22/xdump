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
#include "xdump/core/action/claims.hpp"
#include "xdump/core/action/Files.hpp"
#include "xdump/core/action/edit.hpp"
#include "xdump/core/safety/diff.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <optional>

static bool present(const std::filesystem::path& path)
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

// A record of the file at `target`
static xdump::action::Matches holding(const std::string& target)
{
    return [target](const x::app::Value& record) {return record.value("target", "") == target;};
}

// An earlier step of the plan writes there
static bool written_earlier(const xdump::plan::Plan& plan, const std::filesystem::path& target)
{
    return std::any_of(plan.steps.begin(), plan.steps.end(), [&](const xdump::plan::Step& step) {
        if (step.operation == xdump::plan::Operation::Copy || step.operation == xdump::plan::Operation::Link)
            return step.target == target;
        return step.command.size() > 1 && step.command.front() == "install" && step.command.back() == target.string();
    });
}

// The record takes what was there before xdump from whoever wrote first by the time the step runs: an earlier one of
// the plan may have failed, then it is what this module saw
static void keep_original(xdump::plan::Step& step, const bool existed, const std::string& backup)
{
    step.prepare = [existed, backup](xdump::plan::Step& written, const xdump::plan::Journal& journal, xdump::host::IHost&) {
        if (!written.record.is_object()) return true;

        const std::string target = written.record.value("target", "");

        written.record["existed"] = existed;
        written.record["backup"] = backup;
        for (const std::string& module: journal.modules()) {
            for (const x::app::Value& record: journal.records(module)) {
                if (record.value("kind", "") != "file" || record.value("target", "") != target) continue;
                written.record["existed"] = record.value("existed", false);
                written.record["backup"] = record.value("backup", "");
                return true;
            }
        }
        return true;
    };
}

void xdump::action::Files::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    std::vector<std::string> missing;

    for (const xdump::action::Placement& placement: xdump::action::placements(context, module, &missing)) {
        const std::string target = placement.target.string();
        const std::string before = xdump::action::file_mark(placement.target);
        const std::string after = wanted_mark(placement);
        const bool earlier = written_earlier(plan, placement.target);

        if (before == "folder") {
            plan.notices.push_back(module.name + ": " + placement.declared + " is a folder, never replaced: skipped");
            continue;
        }

        const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(target));
        const std::vector<xdump::action::Claim> others =
            xdump::action::other_claims(context, plan, module.name, this->kind(), holding(target));
        xdump::action::note_conflict(others, module.name, placement.declared, [&](const x::app::Value& other) {
            return other.value("written", "") != after;
        }, plan);

        const bool existed = !before.empty();
        const std::filesystem::path backup = xdump::action::backup_path(context, module.name, placement.target, placement.root);
        const x::app::Value* first = xdump::action::first_claim(mine, others);
        x::app::Value record = {
            {"kind", "file"}, {"target", target}, {"existed", first ? first->value("existed", false) : existed},
            {"backup", first ? first->value("backup", "") : existed ? backup.string() : ""}, {"root", placement.root},
            {"written", after}, {"source", placement.source.string()}, {"link", placement.link},
        };

        if (before == after && !earlier) {
            if (mine.empty() && !others.empty())
                xdump::action::hand_over(module.name, record, placement.declared, plan);
            continue;
        }
        if (existed) xdump::action::backup_steps(module.name, placement.target, backup, placement.root, plan);

        xdump::plan::Step step = write_step(module.name, placement);
        if (!before.starts_with("link:")) step.detail = xdump::safety::line_diff(content(placement.target), content(placement.source));
        if (std::none_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {return old.value("written", "") == after;}))
            step.record = std::move(record);
        keep_original(step, existed, existed ? backup.string() : "");
        if (const std::optional<xdump::safety::Risk> risk = xdump::safety::path_risk(placement.declared)) plan.risks.insert(*risk);
        plan.steps.push_back(std::move(step));
    }
    for (const std::string& source: missing)
        plan.notices.push_back(module.name + ": file missing from the profile: " + source);
}

// Another module keeps the file: where this one wrote over it, the file of a module staying applied comes back
static void leave_file(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::vector<xdump::action::Claim>& owners, const std::size_t index, xdump::plan::Plan& plan)
{
    const std::filesystem::path target = record.value("target", "");
    const std::string written = record.value("written", "");
    const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
    const x::app::Value theirs = staying ? staying->record : x::app::Value::object();
    const xdump::action::Placement placement = {theirs.value("source", ""), target, target.string(),
        theirs.value("link", false), record.value("root", false)};

    if (!staying || xdump::action::file_mark(target) != written || theirs.value("written", "") == written) {
        xdump::action::forget_record(module, target.string() + " is left to " + (staying ? staying : &owners.back())->module,
            index, plan);
        return;
    }
    if (placement.source.empty() || wanted_mark(placement) != theirs.value("written", "")) {
        plan.notices.push_back(module.name + ": the file of " + staying->module + " changed in the profile, " + target.string() +
            " is left as it is, apply " + staying->module + " again");
        xdump::action::forget_record(module, target.string() + " left as it is", index, plan);
        return;
    }

    xdump::plan::Step step = write_step(module.name, placement);
    step.title = "put back " + target.string() + " of " + staying->module;
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}

void xdump::action::Files::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::filesystem::path target = record.value("target", "");
    const std::filesystem::path backup = record.value("backup", "");
    const bool existed = record.value("existed", false);
    const bool root = record.value("root", false);
    const std::string now = xdump::action::file_mark(target);

    if (target.empty() || now == "folder") {
        xdump::action::forget_record(module, target.string() + " left as it is", index, plan);
        return;
    }

    const std::vector<xdump::action::Claim> claims =
        xdump::action::other_claims(context, {}, module.name, this->kind(), holding(target.string()));
    const std::vector<xdump::action::Claim> owners = xdump::action::remaining(context, claims);

    if (!owners.empty()) {
        leave_file(context, module, record, owners, index, plan);
        return;
    }
    if (!existed && now.empty()) {
        xdump::action::forget_record(module, target.string() + " left as it is", index, plan);
        return;
    }
    if (existed && !present(backup)) {
        plan.notices.push_back(module.name + ": backup lost, " + target.string() + " can't be restored: " + backup.string());
        return;
    }

    // Written by xdump, for this module or for another one of the same file
    const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(target.string()));
    const bool ours = std::any_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {return old.value("written", "") == now;})
        || std::any_of(claims.begin(), claims.end(), [&](const xdump::action::Claim& claim) {return claim.record.value("written", "") == now;});

    // Changed since the apply: kept aside before being replaced
    if (!now.empty() && !ours) {
        const std::filesystem::path aside = xdump::action::backup_path(context, module.name, target, root);
        xdump::action::backup_steps(module.name, target, aside, root, plan);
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
