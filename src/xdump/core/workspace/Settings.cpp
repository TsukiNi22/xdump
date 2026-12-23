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
##  @file Settings.cpp

File Description:
##  Settings of xdump and the search of the profile
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/workspace/Settings.hpp"
#include <x/app/paths/Paths.hpp>
#include <system_error>
#include <string>

std::filesystem::path xdump::workspace::Settings::profile(void) const
{
    const std::string folder = this->_document.get("profile", "");

    return folder.empty() ? std::filesystem::path() : std::filesystem::path(folder);
}

void xdump::workspace::Settings::setProfile(const std::filesystem::path& folder)
{
    this->_document.set("profile", folder.string());
    this->_document.save();
}

std::filesystem::path xdump::workspace::Settings::syncFolder(const std::filesystem::path& profile) const
{
    const x::app::Value folders = this->_document.values().value("sync", x::app::Value::object());

    return std::filesystem::path(x::app::string_member(folders, profile.string().c_str()));
}

void xdump::workspace::Settings::setSyncFolder(const std::filesystem::path& profile, const std::filesystem::path& folder)
{
    // A path holds dots: not a key of the Document
    x::app::Value& values = this->_document.values();

    if (!values.contains("sync") || !values.at("sync").is_object()) values["sync"] = x::app::Value::object();
    if (folder.empty()) (void)values["sync"].erase(profile.string());
    else values["sync"][profile.string()] = folder.string();
    this->_document.save();
}

void xdump::workspace::Settings::setOption(std::string_view key, const std::string& value)
{
    this->_document.set(key, value);
    this->_document.save();
}

std::filesystem::path xdump::workspace::find_profile(std::string_view asked, std::string_view environment,
    const xdump::workspace::Settings& settings, const std::filesystem::path& current)
{
    std::error_code error;

    if (!asked.empty()) return std::filesystem::absolute(x::app::expand_home(asked));
    if (!environment.empty()) return std::filesystem::absolute(x::app::expand_home(environment));
    if (!settings.profile().empty()) return settings.profile();
    if (std::filesystem::is_regular_file(current / "xdump.toml", error)) return current;
    throw utils::exception::ErrorException(utils::exception::InternalCode::Read,
        "no profile: give one with --profile, or choose it with `xdump profile <folder>`");
}
