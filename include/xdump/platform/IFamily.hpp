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
##  @file IFamily.hpp

File Description:
##  What differs between the Linux families: the package manager
\**************************************************************/
#ifndef XDUMP_IFAMILY_H
    #define XDUMP_IFAMILY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/process/Command.hpp> // x::app::CommandResult
    #include <string_view>               // std::string_view
    #include <optional>                  // std::optional
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <set>                       // std::set

namespace xdump::platform { // namespace start
//----------------------------------------------------------------//
/* TYPEDEF */

using Words = std::vector<std::string>;    // a command, or names
using PackageSet = std::set<std::string>;

//----------------------------------------------------------------//
/* CLASS */

class IFamily {
    public:
        // ---------- Pre-Function -------- //
        /* getter */
        _nodiscard virtual std::string_view name(void) const = 0; // "fedora", "debian", "arch"
        /* installed */
        _nodiscard virtual xdump::platform::Words installedCommand(void) const = 0;
        _nodiscard virtual xdump::platform::PackageSet parseInstalled(std::string_view output) const = 0;
        _nodiscard virtual xdump::platform::Words userInstalledCommand(void) const = 0; // the ones asked for, for the capture
        /* repositories */
        _nodiscard virtual xdump::platform::Words availableCommand(const xdump::platform::Words& names) const = 0;
        _nodiscard virtual std::optional<xdump::platform::PackageSet> parseAvailable(const x::app::CommandResult& result) const = 0; // nullopt: can't tell
        /* changes, run as root */
        _nodiscard virtual xdump::platform::Words installCommand(const xdump::platform::Words& names) const = 0;
        _nodiscard virtual xdump::platform::Words removeCommand(const xdump::platform::Words& names) const = 0;
        /* boot */
        _nodiscard virtual xdump::platform::Words bootMenuCommand(void) const = 0; // regenerates the menu of GRUB, as root
        // ----------- Destructor --------- //
        virtual ~IFamily() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::unique_ptr<xdump::platform::IFamily> make_family(std::string_view name); // throws InvalidArgument

// Family of the content of /etc/os-release, from ID then ID_LIKE. nullopt: not one of the three
_nodiscard std::optional<std::string> detect_family(std::string_view osRelease);

// The command with the words added at its end
_nodiscard xdump::platform::Words with_words(xdump::platform::Words command, const xdump::platform::Words& words);

// Every non empty line, trimmed
_nodiscard std::vector<std::string> split_lines(std::string_view text);

} // namespace end
#endif /* XDUMP_IFAMILY_H */
