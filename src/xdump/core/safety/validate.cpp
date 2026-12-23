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
##  @file validate.cpp

File Description:
##  Checks of the words a profile gives to commands and of its paths
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include <system_error>
#include <algorithm>
#include <string>

bool xdump::safety::is_identifier(std::string_view name)
{
    if (name.empty() || name.size() > 64 || name.front() == '-') return false;
    return std::all_of(name.begin(), name.end(), [](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

std::string xdump::safety::slug(std::string_view name)
{
    std::string text;

    for (const char c: name) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) text += c;
        else if (c >= 'A' && c <= 'Z') text += static_cast<char>(c - 'A' + 'a');
        else if (!text.empty() && text.back() != '-') text += '-';
    }
    if (!text.empty() && text.back() == '-') text.pop_back();
    return text;
}

bool xdump::safety::is_token(std::string_view word)
{
    constexpr std::string_view others = "._+-@:/";

    if (word.empty() || word.size() > 200 || word.front() == '-') return false;
    return std::all_of(word.begin(), word.end(), [&](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || others.find(c) != std::string_view::npos;
    });
}

bool xdump::safety::is_inside(const std::filesystem::path& relative)
{
    if (relative.empty() || relative.is_absolute()) return false;
    return std::all_of(relative.begin(), relative.end(), [](const std::filesystem::path& part) {return part != "..";});
}

bool xdump::safety::is_under(const std::filesystem::path& path, const std::filesystem::path& folder)
{
    std::error_code error;
    const std::filesystem::path real = std::filesystem::weakly_canonical(path, error);
    if (error) return false;
    const std::filesystem::path base = std::filesystem::weakly_canonical(folder, error);
    if (error) return false;

    const std::filesystem::path relative = real.lexically_relative(base);
    return !relative.empty() && (relative == "." || xdump::safety::is_inside(relative));
}

bool xdump::safety::is_grub_name(std::string_view name)
{
    if (!name.starts_with("GRUB_") || name.size() > 100) return false;
    return std::all_of(name.begin(), name.end(), [](const char c) {return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';});
}

bool xdump::safety::is_grub_value(std::string_view value)
{
    if (value.size() > 4096) return false;
    return std::all_of(value.begin(), value.end(), [](const char c) {
        const bool control = (c >= '\0' && c < ' ') || c == '\x7f';
        return !control && c != '"' && c != '\\' && c != '$' && c != '`';
    });
}

bool xdump::safety::is_pam_module(std::string_view module)
{
    if (!module.starts_with("pam_") || !module.ends_with(".so") || module == "pam_permit.so") return false;
    return xdump::safety::is_token(module) && module.find('/') == std::string_view::npos;
}

bool xdump::safety::is_pam_argument(std::string_view argument)
{
    if (argument.empty() || argument.size() > 1024) return false;
    return std::all_of(argument.begin(), argument.end(), [](const char c) {
        return c > ' ' && c < '\x7f' && c != '#' && c != '[' && c != ']' && c != '\\';
    });
}
