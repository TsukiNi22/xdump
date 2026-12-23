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
##  @file Context.cpp

File Description:
##  What the actions need to know about the system and the profile
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/plan/Context.hpp"
#include <x/app/text.hpp>

const xdump::platform::PackageSet& xdump::plan::Inventory::packages(xdump::host::IHost& host, const xdump::platform::IFamily& family)
{
    if (!this->_packages.has_value()) {
        const x::app::CommandResult result = host.query(family.installedCommand());
        this->_packages = (result.code == 0) ? family.parseInstalled(result.output) : xdump::platform::PackageSet{};
    }
    return *this->_packages;
}

const xdump::platform::PackageSet& xdump::plan::Inventory::flatpaks(xdump::host::IHost& host)
{
    if (!this->_flatpaks.has_value()) {
        const x::app::CommandResult result = host.query({"flatpak", "list", "--app", "--columns=application"});
        const std::vector<std::string> lines = xdump::platform::split_lines((result.code == 0) ? result.output : "");
        this->_flatpaks = xdump::platform::PackageSet(lines.begin(), lines.end());
    }
    return *this->_flatpaks;
}

std::filesystem::path xdump::plan::target_path(const xdump::plan::Context& context, std::string_view target)
{
    if (target.starts_with("~/")) return context.home / target.substr(2);
    const std::filesystem::path path(target);
    // A path of the home written in full stays in the home
    if (xdump::safety::is_under(path, context.home)) return path;
    return context.systemRoot / path.relative_path();
}

std::string xdump::plan::desktop_name(std::string_view current)
{
    const std::size_t colon = current.rfind(':');

    if (colon != std::string_view::npos) current.remove_prefix(colon + 1);
    return x::app::lower(current);
}
