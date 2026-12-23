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
##  @file Debian.cpp

File Description:
##  Debian family: dpkg and apt
\**************************************************************/
#include "xdump/platform/linux/debian/Debian.hpp"

xdump::platform::Words xdump::platform::Debian::installedCommand(void) const
{
    return {"dpkg-query", "-W", "-f", "${Package} ${db:Status-Status}\\n"};
}

xdump::platform::PackageSet xdump::platform::Debian::parseInstalled(std::string_view output) const
{
    constexpr std::string_view installed = " installed";
    xdump::platform::PackageSet names;

    for (const std::string& line: xdump::platform::split_lines(output))
        if (line.ends_with(installed)) names.insert(line.substr(0, line.size() - installed.size()));
    return names;
}

xdump::platform::Words xdump::platform::Debian::userInstalledCommand(void) const
{
    return {"apt-mark", "showmanual"};
}

xdump::platform::Words xdump::platform::Debian::availableCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"apt-cache", "--no-all-versions", "show"}, names);
}

// apt-cache fails as soon as one name is unknown, the known ones are still printed
std::optional<xdump::platform::PackageSet> xdump::platform::Debian::parseAvailable(const x::app::CommandResult& result) const
{
    constexpr std::string_view field = "Package: ";
    xdump::platform::PackageSet names;

    for (const std::string& line: xdump::platform::split_lines(result.output))
        if (line.starts_with(field)) names.insert(line.substr(field.size()));
    if (names.empty() && result.code != 0 && result.output.find("Unable to locate") == std::string::npos) return std::nullopt;
    return names;
}

xdump::platform::Words xdump::platform::Debian::installCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"apt-get", "install", "-y"}, names);
}

xdump::platform::Words xdump::platform::Debian::removeCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"apt-get", "remove", "-y"}, names);
}
