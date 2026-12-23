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
##  @file edit.cpp

File Description:
##  Backup and rewrite of system files
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/edit.hpp"
#include "xdump/core/safety/diff.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <utility>

std::filesystem::path xdump::action::backup_path(const xdump::plan::Context& context, const std::string& module,
    const std::filesystem::path& file, const bool root)
{
    const std::filesystem::path folder = root ? context.systemRoot / "var/lib/xdump/backup" : context.state / "backup";

    return folder / context.run / module / file.relative_path();
}

void xdump::action::backup_steps(const std::string& module, const std::filesystem::path& file, const std::filesystem::path& backup,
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

std::optional<std::string> xdump::action::planned_text(const xdump::plan::Plan& plan, const std::filesystem::path& file)
{
    std::error_code error;

    for (auto step = plan.steps.rbegin(); step != plan.steps.rend(); ++step)
        if (step->staged.has_value() && step->target == file) return step->staged;
    if (std::filesystem::is_symlink(file, error) || !std::filesystem::is_regular_file(file, error)) return std::nullopt;
    return x::app::read_file(file);
}

xdump::plan::Step& xdump::action::rewrite_file(const xdump::plan::Context& context, const std::string& module,
    const std::filesystem::path& file, const xdump::action::Edit& edit, xdump::plan::Plan& plan)
{
    const std::string before = xdump::action::planned_text(plan, file).value_or("");
    const std::string text = edit(before);
    const bool root = xdump::plan::needs_root_path(context, file);

    xdump::action::backup_steps(module, file, xdump::action::backup_path(context, module, file, root), root, plan);

    xdump::plan::Step step;
    step.module = module;
    step.title = "write " + file.string();
    step.root = root;
    step.source = context.state / "staging" / context.run / module / (std::to_string(plan.steps.size()) + "-" + file.filename().string());
    step.target = file;
    step.staged = text;
    step.command = {"install", "-m", "0644", "--", step.source.string(), file.string()};
    step.detail = xdump::safety::line_diff(before, text);
    step.prepare = [file, edit](xdump::plan::Step& written, const xdump::plan::Journal&, xdump::host::IHost&) {
        const std::optional<std::string> current = xdump::action::planned_text({}, file);
        if (!current.has_value()) return false;
        written.staged = edit(*current);
        return true;
    };
    plan.steps.push_back(std::move(step));
    return plan.steps.back();
}

std::vector<std::string> xdump::action::text_lines(std::string_view text)
{
    std::vector<std::string> lines;

    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        lines.emplace_back(text.substr(0, end));
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return lines;
}

std::string xdump::action::joined_lines(const std::vector<std::string>& lines)
{
    std::string text;

    for (const std::string& line: lines)
        text += line + "\n";
    return text;
}
