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
##  @file SystemHost.hpp

File Description:
##  Host of the real system: the only code that runs anything as root
\**************************************************************/
#ifndef XDUMP_SYSTEMHOST_H
    #define XDUMP_SYSTEMHOST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../core/host/IHost.hpp" // xdump::host::IHost
    #include <optional>               // std::optional

namespace xdump::helper { // namespace start
//----------------------------------------------------------------//
/* CLASS */

// One shown command at a time, through sudo or pkexec. No shell, no resident root process
class SystemHost: public xdump::host::IHost {
    private:
        std::optional<x::app::Elevation> _elevation; // nullopt: no way to ask for the password

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::app::CommandResult query(const std::vector<std::string>& command) override;
        _nodiscard x::app::CommandResult run(const std::vector<std::string>& command, const x::app::OutputLine& line) override;
        _nodiscard x::app::PrivilegedResult elevate(const std::vector<std::string>& command, const x::app::OutputLine& line) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::optional<x::app::Elevation>& elevation(void) const {return this->_elevation;};

        // ---------- Constructor --------- //
        SystemHost(): _elevation{x::app::find_elevation()} { /* Nothing */ };
        explicit SystemHost(const std::optional<x::app::Elevation> elevation): _elevation{elevation} { /* Nothing */ };
};

} // namespace end
#endif /* XDUMP_SYSTEMHOST_H */
