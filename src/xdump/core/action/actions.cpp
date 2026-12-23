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
##  @file actions.cpp

File Description:
##  The actions of a module, in the order they are applied
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/Shortcuts.hpp"
#include "xdump/core/action/BootOrder.hpp"
#include "xdump/core/action/Packages.hpp"
#include "xdump/core/action/Services.hpp"
#include "xdump/core/action/Plymouth.hpp"
#include "xdump/core/action/Flatpak.hpp"
#include "xdump/core/action/Desktop.hpp"
#include "xdump/core/action/IAction.hpp"
#include "xdump/core/action/Script.hpp"
#include "xdump/core/action/Files.hpp"
#include "xdump/core/action/Udev.hpp"
#include "xdump/core/action/Grub.hpp"
#include "xdump/core/action/Pam.hpp"
#include <string>

std::vector<std::unique_ptr<xdump::action::IAction>> xdump::action::make_actions(void)
{
    std::vector<std::unique_ptr<xdump::action::IAction>> actions;

    actions.push_back(std::make_unique<xdump::action::Packages>());
    actions.push_back(std::make_unique<xdump::action::Flatpak>());
    actions.push_back(std::make_unique<xdump::action::Files>());
    actions.push_back(std::make_unique<xdump::action::Udev>());
    actions.push_back(std::make_unique<xdump::action::Services>());
    actions.push_back(std::make_unique<xdump::action::Desktop>());
    actions.push_back(std::make_unique<xdump::action::Shortcuts>());
    actions.push_back(std::make_unique<xdump::action::Grub>());
    actions.push_back(std::make_unique<xdump::action::Plymouth>());
    actions.push_back(std::make_unique<xdump::action::BootOrder>());
    actions.push_back(std::make_unique<xdump::action::Pam>());
    actions.push_back(std::make_unique<xdump::action::Script>());
    return actions;
}

void xdump::action::forget_record(const xdump::profile::Module& module, std::string_view title, const std::size_t index, xdump::plan::Plan& plan)
{
    xdump::plan::Step step;

    step.module = module.name;
    step.title = std::string(title);
    step.operation = xdump::plan::Operation::Forget;
    step.consumes = index;
    plan.steps.push_back(std::move(step));
}

void xdump::action::hand_over(const std::string& owner, const x::app::Value& record, std::string_view what, xdump::plan::Plan& plan)
{
    xdump::plan::Step step;

    step.module = owner;
    step.title = "keep track of " + std::string(what);
    step.operation = xdump::plan::Operation::Forget;
    step.record = record;
    plan.steps.push_back(std::move(step));
}
