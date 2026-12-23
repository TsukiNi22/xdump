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
##  @file Module.hpp

File Description:
##  Module of a profile: what it installs, writes, enables and sets at boot and login
\**************************************************************/
#ifndef XDUMP_MODULE_H
    #define XDUMP_MODULE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <filesystem> // std::filesystem::path
    #include <string>     // std::string
    #include <vector>     // std::vector
    #include <map>        // std::map

namespace xdump::profile { // namespace start
//----------------------------------------------------------------//
/* ENUM */

enum class FileMode {
    Copy,
    Link,
};

//----------------------------------------------------------------//
/* STRUCT */

struct FileEntry {
    std::string source; // in the profile folder, a file or a folder
    std::string target; // absolute, or from ~
    xdump::profile::FileMode mode = xdump::profile::FileMode::Copy;
};

struct ServiceEntry {
    std::string name; // unit: "podman.socket"
    bool user = true; // unit of the user, else of the system
};

// A gsettings key, or a dconf path as `key` when `schema` is empty
struct SettingEntry {
    std::string schema; // "org.gnome.desktop.interface", "schema:/path/" when relocatable
    std::string key;    // "color-scheme", "/org/gnome/shell/extensions/example/size"
    std::string value;  // text of GVariant, as `gsettings set` and `dconf write` take it
};

// A custom keyboard shortcut of GNOME
struct ShortcutEntry {
    std::string name;
    std::string binding; // "<Super>Return"
    std::string command;
};

// Names of the themes, empty: left as it is
struct Theme {
    std::string colorScheme; // "default", "prefer-dark", "prefer-light"
    std::string gtk;
    std::string icons;
    std::string cursor;
};

// A variable of /etc/default/grub
struct GrubEntry {
    std::string name;  // "GRUB_TIMEOUT"
    std::string value; // without its quotes
};

// A line of authentication added to a PAM service, a security key for example
struct PamEntry {
    std::string service; // file of /etc/pam.d: "sudo"
    std::string control; // "sufficient" or "optional": never one that could lock a login
    std::string module;  // "pam_u2f.so"
    std::vector<std::string> arguments;
};

// Every list given must match, an empty list always does
struct Condition {
    std::vector<std::string> families; // "fedora", "debian", "arch"
    std::vector<std::string> desktops; // "gnome", "kde"...
};

struct Module {
    std::string name; // of its folder
    std::string title;
    std::string description;
    std::string category;
    std::vector<std::string> needs; // modules applied before
    xdump::profile::Condition when;
    bool optional = false; // only applied when named
    std::vector<std::string> packages; // every family
    std::map<std::string, std::vector<std::string>> familyPackages;
    std::map<std::string, std::map<std::string, std::string>> names; // <common, <family, package>>, "": not there
    std::vector<std::string> flatpaks;
    std::vector<xdump::profile::FileEntry> files;
    std::vector<xdump::profile::ServiceEntry> services;
    xdump::profile::Theme theme;
    std::vector<xdump::profile::SettingEntry> settings;
    std::vector<xdump::profile::ShortcutEntry> shortcuts;
    std::vector<xdump::profile::GrubEntry> grub;
    std::string plymouth; // boot screen theme, empty: left as it is
    std::vector<std::string> bootOrder; // labels of the firmware entries, first booted first
    std::vector<xdump::profile::PamEntry> pam;
    std::filesystem::path folder; // modules/<name>
    bool applyScript = false; // apply.sh is there
    bool revertScript = false;
    bool statusScript = false;
    bool rootScript = false; // apply.sh and revert.sh run as root
};

} // namespace end
#endif /* XDUMP_MODULE_H */
