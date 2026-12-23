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
##  @file Runner.cpp

File Description:
##  Runs a plan step by step, the journal written after each one
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/plan/Runner.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <functional>
#include <set>

// The target replaced at once by what `make` puts beside it: never half written, a link there never followed
static std::error_code replace(const std::filesystem::path& target,
    const std::function<void(const std::filesystem::path&, std::error_code&)>& make)
{
    std::filesystem::path temporary = target;
    std::error_code error;
    std::error_code ignored;

    temporary += ".xdump-new";
    (void)std::filesystem::create_directories(target.parent_path(), error);
    if (error) return error;
    (void)std::filesystem::remove(temporary, ignored);
    make(temporary, error);
    if (!error) std::filesystem::rename(temporary, target, error);
    if (error) (void)std::filesystem::remove(temporary, ignored);
    return error;
}

static std::error_code files(const xdump::plan::Step& step)
{
    std::error_code error;

    switch (step.operation) {
        case xdump::plan::Operation::Copy:
            return replace(step.target, [&](const std::filesystem::path& temporary, std::error_code& failure) {
                if (std::filesystem::is_symlink(step.source)) std::filesystem::copy_symlink(step.source, temporary, failure);
                else (void)std::filesystem::copy_file(step.source, temporary, failure);
            });
        case xdump::plan::Operation::Link:
            return replace(step.target, [&](const std::filesystem::path& temporary, std::error_code& failure) {
                std::filesystem::create_symlink(step.source, temporary, failure);
            });
        case xdump::plan::Operation::Remove:
            (void)std::filesystem::remove(step.target, error); // one file or link, never a tree
            break;
        default: break;
    }
    return error;
}

void xdump::plan::check_gate(const xdump::plan::Plan& plan, const xdump::plan::Gate& gate)
{
    if (!gate.trusted)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "the profile is not approved: review it, then `xdump trust`");
    if (!plan.risks.empty() && (gate.expected.empty() || gate.confirmation != gate.expected))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnauthorizedCall,
            "risky changes: the confirmation is the name of this computer, " + gate.expected);
}

bool xdump::plan::Runner::execute_(const xdump::plan::Step& step, const x::app::OutputLine& line, xdump::plan::Report& report) const
{
    const std::string where = step.module + ": " + step.title + ": ";

    if (step.staged.has_value()) x::app::write_file(step.source, *step.staged);

    if (step.operation == xdump::plan::Operation::Run) {
        int code = -1;
        if (step.root) {
            const x::app::PrivilegedResult result = this->_host.elevate(step.command, line);
            report.refused = result.refused;
            code = result.code;
        } else
            code = this->_host.run(step.command, line).code;

        if (code == 0 && !report.refused) return true;
        report.errors.push_back(where + (report.refused ? "the password of root was not given" : "exit code " + std::to_string(code)));
        return false;
    }

    const std::error_code error = files(step);
    if (!error) return true;
    report.errors.push_back(where + error.message());
    return false;
}

xdump::plan::Report xdump::plan::Runner::run(const xdump::plan::Plan& plan, const xdump::plan::Gate& gate, const x::app::OutputLine& line)
{
    std::set<std::string> broken;
    xdump::plan::Report report;

    xdump::plan::check_gate(plan, gate);
    if (!plan.steps.empty()) x::app::make_private_folder(this->_state);

    for (const xdump::plan::Step& planned: plan.steps) {
        if (report.refused || broken.contains(planned.module)) {++report.skipped; continue;}
        if (line) line("== " + planned.module + ": " + planned.title);

        xdump::plan::Step step = planned;
        if (step.prepare && !step.prepare(step, this->_journal, this->_host)) {
            report.errors.push_back(step.module + ": " + step.title + ": what it changes is not there anymore");
            ++report.failed;
            (void)broken.insert(step.module);
            continue;
        }

        // Written before the step runs: stopped or failed half way, the journal still says what is left to do
        const bool first = step.recordedFirst && !step.record.is_null();
        if (!step.completes.is_null()) this->_journal.mark(step.module, step.completes, true);
        if (first) this->_journal.append(step.module, step.record);

        if (!this->execute_(step, line, report)) {
            // Refused: nothing ran
            if (first && report.refused) this->_journal.remove(step.module, this->_journal.records(step.module).size() - 1);
            ++report.failed;
            (void)broken.insert(step.module);
            continue;
        }
        ++report.done;
        if (!first && !step.record.is_null()) this->_journal.append(step.module, step.record);
        if (!step.completes.is_null()) this->_journal.mark(step.module, step.completes, false);
        if (step.consumes.has_value()) this->_journal.remove(step.module, *step.consumes);
    }
    return report;
}
