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
##  @file Workspace.cpp

File Description:
##  A loaded profile on a system: what every interface works with
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/workspace/Workspace.hpp"
#include <x/app/privilege/Privilege.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/app/system.hpp>
#include <optional>
#include <cstdlib>
#include <utility>

xdump::workspace::Workspace::Workspace(xdump::host::IHost& host, xdump::workspace::System system, std::filesystem::path folder)
: _system{std::move(system)}, _folder{std::move(folder)}, _family{xdump::platform::make_family(this->_system.family)}, _host{host}
{
    this->reload();
}

void xdump::workspace::Workspace::reload(void)
{
    xdump::plan::EngineSettings settings{this->_system.state, this->_system.home, this->_system.systemRoot, this->_system.desktop};

    this->_engine.reset();
    this->_profile.load(this->_folder);
    this->_engine = std::make_unique<xdump::plan::Engine>(this->_profile, *this->_family, this->_host, std::move(settings));
}

xdump::plan::Report xdump::workspace::Workspace::run(const xdump::plan::Plan& plan, const std::string& confirmation,
    const x::app::OutputLine& line)
{
    const xdump::plan::Gate gate{this->_engine->trusted(), confirmation, this->_system.host};
    xdump::plan::Runner runner(this->_host, this->_engine->journal(), this->_system.state);
    const xdump::plan::Report report = runner.run(plan, gate, line);

    this->_engine->refresh();
    return report;
}

xdump::workspace::System xdump::workspace::this_system(void)
{
    const std::optional<std::string> release = x::app::read_file("/etc/os-release", 64 * 1024);
    const std::optional<std::string> family = release.has_value() ? xdump::platform::detect_family(*release) : std::nullopt;
    const char* desktop = std::getenv("XDG_CURRENT_DESKTOP");
    xdump::workspace::System system;

    if (!family.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "distribution not supported: xdump knows the fedora, debian and arch families");
    system.family = *family;
    system.state = x::app::Paths("xdump").state();
    system.home = x::app::home_folder();
    system.desktop = xdump::plan::desktop_name(desktop != nullptr ? desktop : "");
    system.host = x::app::host_name();
    return system;
}

void xdump::workspace::add_checks(x::app::Doctor& doctor, const std::filesystem::path& folder)
{
    (void)doctor.add("distribution", [](void) -> x::app::CheckResult {
        return {x::app::Health::Ok, xdump::workspace::this_system().family, ""};
    });
    (void)doctor.add("root actions", [](void) -> x::app::CheckResult {
        if (x::app::find_elevation().has_value()) return {x::app::Health::Ok, "a password can be asked", ""};
        return {x::app::Health::Warning, "no way to ask for the password", "install sudo or polkit (pkexec)"};
    });
    (void)doctor.add("flatpak", [](void) -> x::app::CheckResult {
        if (x::app::find_program("flatpak").has_value()) return {x::app::Health::Ok, "found", ""};
        return {x::app::Health::Warning, "not found", "add flatpak to a packages module that comes before the apps"};
    });
    (void)doctor.add("profile", [folder](void) -> x::app::CheckResult {
        xdump::profile::Profile profile;
        if (folder.empty()) return {x::app::Health::Warning, "none chosen", "xdump profile <folder>"};
        profile.load(folder);
        return {x::app::Health::Ok, profile.name() + ", " + std::to_string(profile.modules().size()) + " modules", ""};
    });
}
