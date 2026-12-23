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

void xdump::action::Pam::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    std::vector<std::string> services;

    for (const xdump::profile::PamEntry& entry: module.pam)
        if (std::find(services.begin(), services.end(), entry.service) == services.end()) services.push_back(entry.service);

    // One write per service, with every line it misses
    for (const std::string& service: services) {
        const std::filesystem::path file = service_file(context, service);
        const std::optional<std::string> text = xdump::action::planned_text(plan, file);
        std::error_code error;

        if (std::filesystem::is_symlink(file, error)) {
            plan.notices.push_back(module.name + ": " + file.string() + " is a link, managed by another tool: not edited");
            continue;
        }
        if (!text.has_value()) {
            plan.notices.push_back(module.name + ": no PAM service " + service + " here, skipped");
            continue;
        }

        std::vector<std::string> lines = xdump::action::text_lines(*text);
        std::vector<std::string> added;
        std::size_t position = first_rule(lines);

        for (const xdump::profile::PamEntry& entry: module.pam) {
            const std::string line = xdump::action::pam_line(entry);
            if (entry.service != service || holds(lines, line)) continue;
            (void)lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(position++), line);
            added.push_back(line);
        }
        if (added.empty()) continue;

        xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, xdump::action::joined_lines(lines), plan);

        step.record = {{"kind", "pam"}, {"service", service}, {"lines", added}};
        step.note = "keep a root shell open until a login with the new rule was tried";
        plan.risks.insert(xdump::safety::Risk::Login);
    }
}

void xdump::action::Pam::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::filesystem::path file = service_file(context, record.value("service", ""));
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!text.has_value()) {
        xdump::action::forget_record(module, file.string() + " is gone or managed elsewhere, left as it is", index, plan);
        return;
    }

    std::vector<std::string> lines = xdump::action::text_lines(*text);
    const std::size_t before = lines.size();

    for (const std::string& added: record.value("lines", std::vector<std::string>{})) {
        const std::vector<std::string> expected = words(added);
        const auto it = std::find_if(lines.begin(), lines.end(), [&](const std::string& line) {return words(line) == expected;});
        if (it != lines.end()) (void)lines.erase(it);
    }
    if (lines.size() == before) {
        xdump::action::forget_record(module, "the lines of " + file.string() + " are already gone", index, plan);
        return;
    }

    xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, xdump::action::joined_lines(lines), plan);

    step.consumes = index;
    plan.risks.insert(xdump::safety::Risk::Login);
}
