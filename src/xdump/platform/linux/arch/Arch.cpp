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
##  @file Arch.cpp

File Description:
##  Arch family: pacman
\**************************************************************/
#include "xdump/platform/linux/arch/Arch.hpp"

xdump::platform::Words xdump::platform::Arch::installedCommand(void) const
{
    return {"pacman", "-Qq"};
}

xdump::platform::PackageSet xdump::platform::Arch::parseInstalled(std::string_view output) const
{
    const std::vector<std::string> lines = xdump::platform::split_lines(output);
    return xdump::platform::PackageSet(lines.begin(), lines.end());
}

xdump::platform::Words xdump::platform::Arch::userInstalledCommand(void) const
{
    return {"pacman", "-Qqe"};
}

xdump::platform::Words xdump::platform::Arch::availableCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"pacman", "-Si"}, names);
}

// "Name            : zsh" for every known package, an error for the unknown ones
std::optional<xdump::platform::PackageSet> xdump::platform::Arch::parseAvailable(const x::app::CommandResult& result) const
{
    xdump::platform::PackageSet names;

    for (const std::string& line: xdump::platform::split_lines(result.output)) {
        const std::size_t colon = line.find(" : ");
        if (line.starts_with("Name") && colon != std::string::npos) names.insert(line.substr(colon + 3));
    }
    if (names.empty() && result.code != 0 && result.output.find("was not found") == std::string::npos) return std::nullopt;
    return names;
}

xdump::platform::Words xdump::platform::Arch::installCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"pacman", "-S", "--needed", "--noconfirm"}, names);
}

xdump::platform::Words xdump::platform::Arch::removeCommand(const xdump::platform::Words& names) const
{
    return xdump::platform::with_words({"pacman", "-R", "--noconfirm"}, names);
}
