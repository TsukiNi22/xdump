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
##  @file family.cpp

File Description:
##  Family of the system, and the helpers of the families
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xdump/platform/linux/fedora/Fedora.hpp"
#include "xdump/platform/linux/debian/Debian.hpp"
#include "xdump/platform/linux/arch/Arch.hpp"
#include <algorithm>

std::unique_ptr<xdump::platform::IFamily> xdump::platform::make_family(std::string_view name)
{
    if (name == "fedora") return std::make_unique<xdump::platform::Fedora>();
    if (name == "debian") return std::make_unique<xdump::platform::Debian>();
    if (name == "arch") return std::make_unique<xdump::platform::Arch>();
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "family is fedora, debian or arch, got: " + std::string(name));
}

// Value of a line `KEY="value"` of os-release
static std::string release_value(const std::vector<std::string>& lines, std::string_view key)
{
    const std::string begin = std::string(key) + "=";

    for (const std::string& line: lines) {
        if (!line.starts_with(begin)) continue;
        std::string value = line.substr(begin.size());
        std::erase(value, '"');
        std::erase(value, '\'');
        return value;
    }
    return "";
}

std::optional<std::string> xdump::platform::detect_family(std::string_view osRelease)
{
    const std::vector<std::string> lines = xdump::platform::split_lines(osRelease);
    const std::string ids = " " + release_value(lines, "ID") + " " + release_value(lines, "ID_LIKE") + " ";

    // The first known word wins: ID comes before what the system is like
    std::size_t best = std::string::npos;
    std::optional<std::string> family;
    constexpr std::pair<std::string_view, std::string_view> known[] = {
        {"fedora", "fedora"}, {"rhel", "fedora"}, {"centos", "fedora"},
        {"debian", "debian"}, {"ubuntu", "debian"},
        {"arch", "arch"}, {"archlinux", "arch"},
    };
    for (const auto &[word, result]: known) {
        const std::size_t at = ids.find(" " + std::string(word) + " ");
        if (at < best) {best = at; family = std::string(result);}
    }
    return family;
}

xdump::platform::Words xdump::platform::with_words(xdump::platform::Words command, const xdump::platform::Words& words)
{
    command.insert(command.end(), words.begin(), words.end());
    return command;
}

std::vector<std::string> xdump::platform::split_lines(std::string_view text)
{
    std::vector<std::string> lines;

    while (!text.empty()) {
        const std::size_t end = std::min(text.find('\n'), text.size());
        std::string_view line = text.substr(0, end);
        text.remove_prefix(std::min(end + 1, text.size()));

        const std::size_t first = line.find_first_not_of(" \t\r");
        if (first == std::string_view::npos) continue;
        line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
        lines.emplace_back(line);
    }
    return lines;
}
