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
##  @file Grub.cpp

File Description:
##  Variables of the boot menu
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/claims.hpp"
#include "xdump/core/action/Grub.hpp"
#include "xdump/core/action/edit.hpp"
#include <filesystem>
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <vector>

static std::filesystem::path defaults_file(const xdump::plan::Context& context)
{
    return context.systemRoot / "etc/default/grub";
}

// Index of the line giving its value to the variable, the last one wins. nullopt: not set
static std::optional<std::size_t> assignment(const std::vector<std::string>& lines, const std::string& name)
{
    for (std::size_t i = lines.size(); i-- > 0;) {
        const std::size_t start = lines[i].find_first_not_of(" \t");
        if (start != std::string::npos && lines[i].compare(start, name.size() + 1, name + "=") == 0) return i;
    }
    return std::nullopt;
}

// The value of an assignment, without its quotes
static std::string value_of(const std::string& line)
{
    std::string value = line.substr(line.find('=') + 1);

    if (value.size() > 1 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
        value = value.substr(1, value.size() - 2);
    return value;
}

static bool has_value(const std::vector<std::string>& lines, const xdump::profile::GrubEntry& entry)
{
    const std::optional<std::size_t> index = assignment(lines, entry.name);

    return index.has_value() && value_of(lines[*index]) == entry.value;
}

static xdump::plan::Step regenerate(const xdump::plan::Context& context, const std::string& module)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = "regenerate the boot menu";
    step.command = context.family.bootMenuCommand();
    step.root = true;
    return step;
}

void xdump::action::Grub::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (module.grub.empty()) return;

    const std::optional<std::string> text = xdump::action::planned_text({}, defaults_file(context));

    tally.total += module.grub.size();
    if (!text.has_value()) {tally.unknown = true; return;}

    const std::vector<std::string> lines = xdump::action::text_lines(*text);

    for (const xdump::profile::GrubEntry& entry: module.grub)
        if (has_value(lines, entry)) ++tally.set;
}

// What a record says of the variable, null when it doesn't hold it
static x::app::Value variable_of(const x::app::Value& record, const std::string& name)
{
    for (const x::app::Value& variable: record.value("variables", x::app::Value::array()))
        if (variable.value("name", "") == name) return variable;
    return x::app::Value();
}

// A record of the variable
static xdump::action::Matches holding(const std::string& name)
{
    return [name](const x::app::Value& record) {return !variable_of(record, name).is_null();};
}

// The line of the variable replaced, added when it isn't there. nullopt: taken out
static void set_line(std::vector<std::string>& lines, const std::string& name, const std::optional<std::string>& line)
{
    const std::optional<std::size_t> index = assignment(lines, name);

    if (!line.has_value()) {
        if (index.has_value()) (void)lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(*index));
    } else if (index.has_value())
        lines[*index] = *line;
    else
        lines.push_back(*line);
}

void xdump::action::Grub::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.grub.empty()) return;

    const std::filesystem::path file = defaults_file(context);
    const std::optional<std::string> real = xdump::action::planned_text({}, file);
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!real.has_value() || !text.has_value()) {
        plan.notices.push_back(module.name + ": no " + file.string() + " here, the boot menu settings are skipped");
        return;
    }

    const std::vector<std::string> disk = xdump::action::text_lines(*real);
    const std::vector<std::string> pending = xdump::action::text_lines(*text);
    std::vector<std::pair<std::string, std::string>> lines; // name, line written
    x::app::Value variables = x::app::Value::array();       // the ones to record
    x::app::Value shared = x::app::Value::array();          // there, written by another module

    for (const xdump::profile::GrubEntry& entry: module.grub) {
        const std::string written = entry.name + "=\"" + entry.value + "\"";
        const std::vector<x::app::Value> mine = xdump::action::own_claims(context, module.name, this->kind(), holding(entry.name));
        const std::vector<xdump::action::Claim> others =
            xdump::action::other_claims(context, plan, module.name, this->kind(), holding(entry.name));
        xdump::action::note_conflict(others, module.name, entry.name, [&](const x::app::Value& other) {
            return variable_of(other, entry.name).value("written", "") != written;
        }, plan);

        // The line before xdump is kept once, by whoever wrote first
        const x::app::Value* first = xdump::action::first_claim(mine, others);
        const std::optional<std::size_t> index = assignment(disk, entry.name);
        x::app::Value previous; // null: the line is added
        if (first) previous = variable_of(*first, entry.name).value("previous", x::app::Value());
        else if (index.has_value()) previous = disk[*index];

        const x::app::Value variable = {{"name", entry.name}, {"previous", previous}, {"written", written}};

        // An earlier step of the plan may write another value: this one is then written after it
        if (has_value(disk, entry) && has_value(pending, entry)) {
            if (mine.empty() && !others.empty()) shared.push_back(variable);
            continue;
        }
        lines.emplace_back(entry.name, written);
        if (std::none_of(mine.begin(), mine.end(), [&](const x::app::Value& old) {
                return variable_of(old, entry.name).value("written", "") == written;
            }))
            variables.push_back(variable);
    }
    if (!shared.empty())
        xdump::action::hand_over(module.name, {{"kind", "grub"}, {"variables", shared}}, "the boot menu settings", plan);

    // A menu which failed to be made is made again, even with nothing left to write
    const x::app::Value records = context.journal.records(module.name);
    const bool unfinished = std::any_of(records.begin(), records.end(), [](const x::app::Value& record) {
        return record.value("kind", "") == "grub" && record.value("unfinished", false);
    });

    if (lines.empty() && !unfinished) return;
    if (!lines.empty()) {
        xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, [lines](const std::string& current) {
            std::vector<std::string> edited = xdump::action::text_lines(current);
            for (const auto &[name, line]: lines)
                set_line(edited, name, line);
            return xdump::action::joined_lines(edited);
        }, plan);
        // Unfinished until the menu holds it
        if (!variables.empty()) step.record = {{"kind", "grub"}, {"variables", variables}, {"unfinished", true}};
    }
    plan.steps.push_back(regenerate(context, module.name));
    plan.steps.back().completes = {{"kind", "grub"}};
    plan.risks.insert(xdump::safety::Risk::Boot);
}

// A line to replace, only when it still is `expected`
struct LineChange {
    std::string name;
    std::string expected;
    std::optional<std::string> line; // nullopt: taken out
};

void xdump::action::Grub::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::filesystem::path file = defaults_file(context);
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!text.has_value()) {
        plan.notices.push_back(module.name + ": " + file.string() + " is gone, nothing put back");
        return;
    }

    const std::vector<std::string> lines = xdump::action::text_lines(*text);
    std::vector<LineChange> changes;

    for (const x::app::Value& variable: record.value("variables", x::app::Value::array())) {
        const std::string name = variable.value("name", "");
        const std::string written = variable.value("written", "");
        const bool had = variable.contains("previous") && variable.at("previous").is_string();
        const std::string previous = had ? variable.at("previous").get<std::string>() : "";
        const std::optional<std::size_t> line = assignment(lines, name);

        if (!line.has_value() || (had && lines[*line] == previous)) continue; // already as before

        const std::vector<xdump::action::Claim> claims =
            xdump::action::other_claims(context, {}, module.name, this->kind(), holding(name));
        const std::vector<xdump::action::Claim> owners = xdump::action::remaining(context, claims);

        // Another module keeps the variable: its value comes back where this one wrote over it
        if (!owners.empty()) {
            const xdump::action::Claim* staying = xdump::action::staying_claim(context, owners);
            if (staying && lines[*line] == written)
                changes.push_back({name, written, variable_of(staying->record, name).value("written", written)});
            continue;
        }
        const bool ours = lines[*line] == written || std::any_of(claims.begin(), claims.end(), [&](const xdump::action::Claim& claim) {
            return variable_of(claim.record, name).value("written", "") == lines[*line];
        });
        if (!ours) {
            plan.notices.push_back(module.name + ": " + name + " changed since the apply, left as it is");
            continue;
        }
        changes.push_back({name, lines[*line], had ? std::optional<std::string>(previous) : std::nullopt});
    }
    if (!changes.empty())
        (void)xdump::action::rewrite_file(context, module.name, file, [changes](const std::string& current) {
            std::vector<std::string> edited = xdump::action::text_lines(current);
            for (const LineChange& change: changes) {
                const std::optional<std::size_t> at = assignment(edited, change.name);
                if (at.has_value() && edited[*at] == change.expected) set_line(edited, change.name, change.line);
            }
            return xdump::action::joined_lines(edited);
        }, plan);

    // The record leaves once the menu is regenerated: a failed one is tried again
    xdump::plan::Step step = regenerate(context, module.name);

    step.completes = {{"kind", "grub"}};
    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}
