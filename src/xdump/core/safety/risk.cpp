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
##  @file risk.cpp

File Description:
##  The changes that can lock the user out: boot, udev and login
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/risk.hpp"
#include <filesystem>
#include <utility>
#include <array>

// A path, or the beginning of one when it ends with '*'
static const std::array<std::pair<std::string_view, xdump::safety::Risk>, 30> Sensitive = {{
    {"/etc/pam.d", xdump::safety::Risk::Login},
    {"/etc/security", xdump::safety::Risk::Login},
    {"/etc/sudoers", xdump::safety::Risk::Login},
    {"/etc/sudoers.d", xdump::safety::Risk::Login},
    {"/etc/gdm", xdump::safety::Risk::Login},
    {"/etc/sddm*", xdump::safety::Risk::Login},
    {"/etc/lightdm", xdump::safety::Risk::Login},
    {"/etc/greetd", xdump::safety::Risk::Login},
    {"/etc/login.defs", xdump::safety::Risk::Login},
    {"/etc/nsswitch.conf", xdump::safety::Risk::Login},
    {"/etc/passwd", xdump::safety::Risk::Login},
    {"/etc/shadow", xdump::safety::Risk::Login},
    {"/etc/group", xdump::safety::Risk::Login},
    {"/etc/ssh/sshd_config*", xdump::safety::Risk::Login},
    {"/etc/polkit-1", xdump::safety::Risk::Login},
    {"/etc/udev", xdump::safety::Risk::Udev},
    {"/usr/lib/udev", xdump::safety::Risk::Udev},
    {"/boot", xdump::safety::Risk::Boot},
    {"/etc/default/grub", xdump::safety::Risk::Boot},
    {"/etc/grub.d", xdump::safety::Risk::Boot},
    {"/etc/fstab", xdump::safety::Risk::Boot},
    {"/etc/crypttab", xdump::safety::Risk::Boot},
    {"/etc/dracut*", xdump::safety::Risk::Boot},
    {"/etc/mkinitcpio*", xdump::safety::Risk::Boot},
    {"/etc/modprobe.d", xdump::safety::Risk::Boot},
    {"/etc/modules-load.d", xdump::safety::Risk::Boot},
    {"/etc/kernel", xdump::safety::Risk::Boot},
    {"/etc/plymouth", xdump::safety::Risk::Boot},
    {"/etc/initramfs-tools", xdump::safety::Risk::Boot},
    {"/usr/share/plymouth", xdump::safety::Risk::Boot},
}};

std::string xdump::safety::risk_name(const xdump::safety::Risk risk)
{
    switch (risk) {
        case xdump::safety::Risk::Boot:  return "boot";
        case xdump::safety::Risk::Udev:  return "udev";
        case xdump::safety::Risk::Login: return "login";
    }
    return "";
}

std::optional<xdump::safety::Risk> xdump::safety::path_risk(std::string_view path)
{
    const std::string normal = std::filesystem::path(path).lexically_normal().string();

    for (const auto &[entry, risk]: Sensitive) {
        if (entry.ends_with('*')) {
            if (normal.starts_with(entry.substr(0, entry.size() - 1))) return risk;
        } else if (normal == entry || (normal.starts_with(entry) && normal[entry.size()] == '/'))
            return risk;
    }
    return std::nullopt;
}
