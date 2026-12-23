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
##  @file Plan.cpp

File Description:
##  Plan: every step of an apply or of a revert, known before anything is changed
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/plan/Plan.hpp"
#include <x/app/privilege/Privilege.hpp>
#include <algorithm>
#include <sstream>

bool xdump::plan::needs_root(const xdump::plan::Plan& plan)
{
    return std::any_of(plan.steps.begin(), plan.steps.end(), [](const xdump::plan::Step& step) {return step.root;});
}

std::string xdump::plan::shown_step(const xdump::plan::Step& step)
{
    switch (step.operation) {
        case xdump::plan::Operation::Run:    return x::app::shown_command(step.command);
        case xdump::plan::Operation::Copy:   return "copy " + step.source.string() + " -> " + step.target.string();
        case xdump::plan::Operation::Link:   return "link " + step.target.string() + " -> " + step.source.string();
        case xdump::plan::Operation::Remove: return "remove " + step.target.string();
        case xdump::plan::Operation::Forget: return "nothing to run";
    }
    return "";
}

std::string xdump::plan::shown_plan(const xdump::plan::Plan& plan, const bool details)
{
    std::string text;
    std::string module;

    for (const xdump::plan::Step& step: plan.steps) {
        if (step.module != module) {
            module = step.module;
            text += "\n" + module + "\n";
        }
        text += std::string(step.root ? "  [root] " : "  ") + step.title + "\n";
        text += "      " + xdump::plan::shown_step(step) + "\n";
        if (!step.note.empty()) text += "      note: " + step.note + "\n";
        if (!details) continue;
        std::istringstream lines(step.detail); // as they are: their first character tells what they are
        for (std::string line; std::getline(lines, line);)
            text += "      | " + line + "\n";
    }
    if (plan.steps.empty()) text += "\nnothing to do\n";
    for (const std::string& notice: plan.notices)
        text += "! " + notice + "\n";
    for (const xdump::safety::Risk risk: plan.risks)
        text += "! " + xdump::safety::risk_name(risk) + " changes: a mistake there can lock you out, a confirmation is asked\n";
    if (xdump::plan::needs_root(plan)) text += "! the [root] steps ask for your password\n";
    return text;
}
