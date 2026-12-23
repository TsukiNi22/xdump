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
##  @file Pam.cpp

File Description:
##  Lines added to the PAM services
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/claims.hpp"
#include "xdump/core/action/edit.hpp"
#include "xdump/core/action/Pam.hpp"
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

static std::filesystem::path service_file(const xdump::plan::Context& context, const std::string& service)
{
    return context.systemRoot / "etc/pam.d" / service;
}

static std::vector<std::string> words(std::string_view line)
{
    std::vector<std::string> list;

    while (!line.empty()) {
        const std::size_t end = line.find_first_of(" \t");
        if (end != 0) list.emplace_back(line.substr(0, end));
        line.remove_prefix(end == std::string_view::npos ? line.size() : end + 1);
    }
    return list;
}

// Same line, whatever its blanks
static bool holds(const std::vector<std::string>& lines, const std::string& wanted)
{
    const std::vector<std::string> expected = words(wanted);

    return std::any_of(lines.begin(), lines.end(), [&](const std::string& line) {return words(line) == expected;});
}

// Before the first rule: tried first, the comments of the top stay above
static std::size_t first_rule(const std::vector<std::string>& lines)
{
    std::size_t i = 0;

    for (; i < lines.size(); ++i) {
        const std::vector<std::string> list = words(lines[i]);
        if (!list.empty() && !list.front().starts_with('#')) break;
    }
    return i;
}

std::string xdump::action::pam_line(const xdump::profile::PamEntry& entry)
{
    std::string line = "auth " + entry.control + " " + entry.module;

    for (const std::string& argument: entry.arguments)
        line += " " + argument;
    return line;
}

void xdump::action::Pam::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    for (const xdump::profile::PamEntry& entry: module.pam) {
        const std::optional<std::string> text = xdump::action::planned_text({}, service_file(context, entry.service));

        ++tally.total;
        if (text.has_value() && holds(xdump::action::text_lines(*text), xdump::action::pam_line(entry))) ++tally.set;
    }
}

// A record of lines of the service
static xdump::action::Matches holding(const std::string& service)
{
    return [service](const x::app::Value& record) {return record.value("service", "") == service;};
}

// The record lists the line, whatever its blanks
static bool lists(const x::app::Value& record, const std::string& line)
{
    return holds(record.value("lines", std::vector<std::string>{}), line);
}

// The missing lines, before the first rule
static std::string with_lines(const std::string& text, const std::vector<std::string>& added)
{
    std::vector<std::string> lines = xdump::action::text_lines(text);
    std::size_t position = first_rule(lines);

    for (const std::string& line: added)
        if (!holds(lines, line)) (void)lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(position++), line);
    return xdump::action::joined_lines(lines);
}

// One line of each, the first found
static std::string without_lines(const std::string& text, const std::vector<std::string>& removed)
{
    std::vector<std::string> lines = xdump::action::text_lines(text);

    for (const std::string& line: removed) {
        const std::vector<std::string> expected = words(line);
        const auto it = std::find_if(lines.begin(), lines.end(), [&](const std::string& other) {return words(other) == expected;});
        if (it != lines.end()) (void)lines.erase(it);
    }
    return xdump::action::joined_lines(lines);
}

// Another module giving the same PAM module other arguments for the service
static void note_rules(const std::vector<xdump::action::Claim>& others, const std::string& module,
    const xdump::profile::PamEntry& entry, xdump::plan::Plan& plan)
{
    const std::string line = xdump::action::pam_line(entry);

    xdump::action::note_conflict(others, module, "the " + entry.module + " rule of " + entry.service,
        [&](const x::app::Value& other) {
            for (const std::string& theirs: other.value("lines", std::vector<std::string>{})) {
                const std::vector<std::string> list = words(theirs);
                if (std::find(list.begin(), list.end(), entry.module) != list.end() && list != words(line)) return true;
            }
            return false;
        }, plan);
}

void xdump::action::Pam::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    std::vector<std::string> services;

    for (const xdump::profile::PamEntry& entry: module.pam)
        if (std::find(services.begin(), services.end(), entry.service) == services.end()) services.push_back(entry.service);

    // One write per service, with every line it misses
    for (const std::string& service: services) {
        const std::filesystem::path file = service_file(context, service);
        const std::optional<std::string> text = xdump::action::planned_text({}, file);
        std::error_code error;

        if (std::filesystem::is_symlink(file, error)) {
            plan.notices.push_back(module.name + ": " + file.string() + " is a link, managed by another tool: not edited");
            continue;
        }
        if (!text.has_value()) {
            plan.notices.push_back(module.name + ": no PAM service " + service + " here, skipped");
            continue;
        }

        const std::vector<std::string> disk = xdump::action::text_lines(*text);
        const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(service));
        const std::vector<xdump::action::Claim> others =
            xdump::action::other_claims(context, plan, module.name, this->kind(), holding(service));
        std::vector<std::string> added;    // missing from the file
        std::vector<std::string> recorded; // the ones the module has no record of
        std::vector<std::string> shared;   // there, written by another module

        for (const xdump::profile::PamEntry& entry: module.pam) {
            if (entry.service != service) continue;

            const std::string line = xdump::action::pam_line(entry);
            const bool own = std::any_of(mine.begin(), mine.end(), [&](const x::app::Value& record) {return lists(record, line);});

            note_rules(others, module.name, entry, plan);
            if (holds(disk, line)) {
                const bool claimed = std::any_of(others.begin(), others.end(), [&](const xdump::action::Claim& claim) {
                    return lists(claim.record, line);
                });
                if (!own && claimed && !holds(shared, line)) shared.push_back(line);
                continue;
            }
            if (holds(added, line)) continue;
            added.push_back(line);
            if (!own) recorded.push_back(line);
        }
        if (!shared.empty())
            xdump::action::hand_over(module.name, {{"kind", "pam"}, {"service", service}, {"lines", shared}},
                "the rules of " + service, plan);
        if (added.empty()) continue;

        xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, [added](const std::string& current) {
            return with_lines(current, added);
        }, plan);

        if (!recorded.empty()) step.record = {{"kind", "pam"}, {"service", service}, {"lines", recorded}};
        step.note = "keep a root shell open until a login with the new rule was tried";
        plan.risks.insert(xdump::safety::Risk::Login);
    }
}

void xdump::action::Pam::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::string service = record.value("service", "");
    const std::filesystem::path file = service_file(context, service);
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!text.has_value()) {
        xdump::action::forget_record(module, file.string() + " is gone or managed elsewhere, left as it is", index, plan);
        return;
    }

    const std::vector<xdump::action::Claim> owners =
        xdump::action::remaining(context, xdump::action::other_claims(context, {}, module.name, this->kind(), holding(service)));
    const std::vector<std::string> lines = xdump::action::text_lines(*text);
    std::vector<std::string> removed;

    for (const std::string& added: record.value("lines", std::vector<std::string>{})) {
        const bool kept = std::any_of(owners.begin(), owners.end(), [&](const xdump::action::Claim& claim) {
            return lists(claim.record, added);
        });
        if (!kept && holds(lines, added)) removed.push_back(added);
    }
    if (removed.empty()) {
        xdump::action::forget_record(module, "no line of " + file.string() + " to take out", index, plan);
        return;
    }

    xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, [removed](const std::string& current) {
        return without_lines(current, removed);
    }, plan);

    step.consumes = index;
    plan.risks.insert(xdump::safety::Risk::Login);
}
