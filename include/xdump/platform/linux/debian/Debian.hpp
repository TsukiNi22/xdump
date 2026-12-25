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
##  @file Debian.hpp

File Description:
##  Debian family: dpkg and apt
\**************************************************************/
#ifndef XDUMP_DEBIAN_H
    #define XDUMP_DEBIAN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../../IFamily.hpp" // xdump::platform::IFamily

namespace xdump::platform { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class Debian: public xdump::platform::IFamily {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard xdump::platform::Words installedCommand(void) const override;
        _nodiscard xdump::platform::PackageSet parseInstalled(std::string_view output) const override;
        _nodiscard xdump::platform::Words userInstalledCommand(void) const override;
        _nodiscard xdump::platform::Words availableCommand(const xdump::platform::Words& names) const override;
        _nodiscard std::optional<xdump::platform::PackageSet> parseAvailable(const x::app::CommandResult& result) const override;
        _nodiscard xdump::platform::Words installCommand(const xdump::platform::Words& names) const override;
        _nodiscard xdump::platform::Words removeCommand(const xdump::platform::Words& names) const override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string_view name(void) const override                  {return "debian";};
        // The full path: /usr/sbin is not in the PATH of a Debian user
        _nodiscard xdump::platform::Words bootMenuCommand(void) const override {return {"/usr/sbin/update-grub"};};
};

} // namespace end
#endif /* XDUMP_DEBIAN_H */
