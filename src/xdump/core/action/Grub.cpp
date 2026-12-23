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
#include "xdump/core/action/Grub.hpp"
#include "xdump/core/action/edit.hpp"
#include <filesystem>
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

void xdump::action::Grub::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.grub.empty()) return;

    const std::filesystem::path file = defaults_file(context);
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!text.has_value()) {
        plan.notices.push_back(module.name + ": no " + file.string() + " here, the boot menu settings are skipped");
        return;
    }

    std::vector<std::string> lines = xdump::action::text_lines(*text);
    x::app::Value variables = x::app::Value::array();

    for (const xdump::profile::GrubEntry& entry: module.grub) {
        if (has_value(lines, entry)) continue;

        const std::string written = entry.name + "=\"" + entry.value + "\"";
        const std::optional<std::size_t> index = assignment(lines, entry.name);
        x::app::Value previous; // null: the line is added

        if (index.has_value()) {
            previous = lines[*index];
            lines[*index] = written;
        } else
            lines.push_back(written);
        variables.push_back({{"name", entry.name}, {"previous", previous}, {"written", written}});
    }
    if (variables.empty()) return;

    xdump::plan::Step& step = xdump::action::rewrite_file(context, module.name, file, xdump::action::joined_lines(lines), plan);

    step.record = {{"kind", "grub"}, {"variables", variables}};
    plan.steps.push_back(regenerate(context, module.name));
    plan.risks.insert(xdump::safety::Risk::Boot);
}

void xdump::action::Grub::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::filesystem::path file = defaults_file(context);
    const std::optional<std::string> text = xdump::action::planned_text(plan, file);

    if (!text.has_value()) {
        plan.notices.push_back(module.name + ": " + file.string() + " is gone, nothing put back");
        return;
    }

    std::vector<std::string> lines = xdump::action::text_lines(*text);

    for (const x::app::Value& variable: record.value("variables", x::app::Value::array())) {
        const std::string name = variable.value("name", "");
        const bool had = variable.contains("previous") && variable.at("previous").is_string();
        const std::string previous = had ? variable.at("previous").get<std::string>() : "";
        const std::optional<std::size_t> line = assignment(lines, name);

        if (!line.has_value() || (had && lines[*line] == previous)) continue; // already as before
        if (lines[*line] != variable.value("written", "")) {
            plan.notices.push_back(module.name + ": " + name + " changed since the apply, left as it is");
            continue;
        }
        if (had) lines[*line] = previous;
        else (void)lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(*line));
    }
    if (xdump::action::joined_lines(lines) != *text)
        (void)xdump::action::rewrite_file(context, module.name, file, xdump::action::joined_lines(lines), plan);

    // The record leaves once the menu is regenerated: a failed one is tried again
    xdump::plan::Step step = regenerate(context, module.name);

    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}
