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
##  @file Fedora.cpp

File Description:
##  Fedora family: rpm and dnf
\**************************************************************/
#include "xdump/platform/linux/fedora/Fedora.hpp"

xdump::platform::Words xdump::platform::Fedora::installedCommand(void) const
{
    return {"rpm", "-qa", "--qf", "%{NAME}\\n"};
}

xdump::platform::PackageSet xdump::platform::Fedora::parseInstalled(std::string_view output) const
{
    const std::vector<std::string> lines = xdump::platform::split_lines(output);
    return xdump::platform::PackageSet(lines.begin(), lines.end());
}

xdump::platform::Words xdump::platform::Fedora::userInstalledCommand(void) const
{
    return {"dnf", "repoquery", "--quiet", "--userinstalled", "--qf", "%{name}\\n"};
}

xdump::platform::Words xdump::platform::Fedora::availableCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"dnf", "repoquery", "--quiet", "--qf", "%{name}\\n"}, names);
}

// dnf answers 0 with the names it knows: any other code tells nothing
std::optional<xdump::platform::PackageSet> xdump::platform::Fedora::parseAvailable(const x::app::CommandResult& result) const
{
    if (result.code != 0) return std::nullopt;
    return this->parseInstalled(result.output);
}

xdump::platform::Words xdump::platform::Fedora::installCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"dnf", "install", "-y"}, names);
}

xdump::platform::Words xdump::platform::Fedora::removeCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"dnf", "remove", "-y"}, names);
}
