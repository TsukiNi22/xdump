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
##  @file claims.cpp

File Description:
##  Records of several modules about one thing: who owns it, what was there before, what stays
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/claims.hpp"
#include "xdump/core/plan/Journal.hpp"
#include <algorithm>
#include <set>

static bool about(const x::app::Value& record, std::string_view kind, const xdump::action::Matches& same)
{
    return record.is_object() && record.value("kind", "") == kind && same(record);
}

std::vector<x::app::Value> xdump::action::own_claims(const xdump::plan::Context& context, std::string_view module,
    std::string_view kind, const xdump::action::Matches& same)
{
    std::vector<x::app::Value> claims;

    for (const x::app::Value& record: context.journal.records(module))
        if (about(record, kind, same)) claims.push_back(record);
    return claims;
}

std::vector<xdump::action::Claim> xdump::action::other_claims(const xdump::plan::Context& context, const xdump::plan::Plan& plan,
    std::string_view module, std::string_view kind, const xdump::action::Matches& same)
{
    std::vector<xdump::action::Claim> claims;

    for (const std::string& other: context.journal.modules()) {
        if (other == module) continue;
        for (x::app::Value& record: xdump::action::own_claims(context, other, kind, same))
            claims.push_back({other, std::move(record)});
    }
    for (const xdump::plan::Step& step: plan.steps)
        if (step.module != module && about(step.record, kind, same)) claims.push_back({step.module, step.record});
    return claims;
}

std::vector<xdump::action::Claim> xdump::action::remaining(const xdump::plan::Context& context, std::vector<xdump::action::Claim> claims)
{
    std::erase_if(claims, [&](const xdump::action::Claim& claim) {return context.reverted.contains(claim.module);});
    return claims;
}

const xdump::action::Claim* xdump::action::staying_claim(const xdump::plan::Context& context, const std::vector<xdump::action::Claim>& owners)
{
    for (auto it = owners.rbegin(); it != owners.rend(); ++it)
        if (!context.reverting.contains(it->module)) return &*it;
    return nullptr;
}

const x::app::Value* xdump::action::first_claim(const std::vector<x::app::Value>& own, const std::vector<xdump::action::Claim>& others)
{
    if (!own.empty()) return &own.front();
    if (!others.empty()) return &others.front().record;
    return nullptr;
}

std::optional<std::string> xdump::action::planned_argument(const xdump::plan::Plan& plan, const std::vector<std::string>& command)
{
    for (auto it = plan.steps.rbegin(); it != plan.steps.rend(); ++it) {
        if (command.empty() || it->command.size() != command.size()) continue;
        if (std::equal(command.begin(), command.end() - 1, it->command.begin())) return it->command.back();
    }
    return std::nullopt;
}

void xdump::action::note_conflict(const std::vector<xdump::action::Claim>& others, const std::string& module, std::string_view what,
    const xdump::action::Matches& differs, xdump::plan::Plan& plan)
{
    std::set<std::string> told;

    for (const xdump::action::Claim& claim: others) {
        if (!differs(claim.record) || !told.insert(claim.module).second) continue;
        plan.notices.push_back(module + ": " + std::string(what) + " is also set by " + claim.module +
            " to another value, the last applied wins");
    }
}
