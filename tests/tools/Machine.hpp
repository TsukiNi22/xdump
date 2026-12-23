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
##  @file Machine.hpp

File Description:
##  A temporary computer: a home, a system folder, a profile and the fake host
\**************************************************************/
#ifndef XDUMP_MACHINE_H
    #define XDUMP_MACHINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "xdump/core/workspace/Workspace.hpp" // xdump::workspace::Workspace
    #include "FakeHost.hpp"                       // tests::tools::FakeHost
    #include <x/testkit/Sandbox.hpp>              // x::testkit::Sandbox
    #include <filesystem>                         // std::filesystem::path
    #include <iterator>                           // std::istreambuf_iterator
    #include <fstream>                            // std::ifstream, std::ofstream
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// The file written, with its folders
inline void write(const std::filesystem::path& file, const std::string& content)
{
    (void)std::filesystem::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << content;
}

_nodiscard inline std::string read(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

//----------------------------------------------------------------//
/* CLASS */

class Machine {
    private:
        x::testkit::Sandbox _sandbox;

    public:
        tests::tools::FakeHost host;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::filesystem::path profile(void) const {return this->_sandbox.path("profile");};
        _nodiscard inline std::filesystem::path home(void) const    {return this->_sandbox.path("home");};
        _nodiscard inline std::filesystem::path root(void) const    {return this->_sandbox.path("root");};
        _nodiscard inline std::filesystem::path state(void) const   {return this->_sandbox.path("state");};

        inline void module(const std::string& name, const std::string& toml) const
        {
            tests::tools::write(this->profile() / "modules" / name / "module.toml", toml);
        };

        // xdump.toml listing the modules
        inline void listing(const std::vector<std::string>& names, const std::string& more = "") const
        {
            std::string text = "name = \"test\"\nmodules = [";

            for (const std::string& name: names)
                text += "\"" + name + "\", ";
            tests::tools::write(this->profile() / "xdump.toml", text + "]\n" + more);
        };

        _nodiscard inline xdump::workspace::System system(void) const
        {
            (void)std::filesystem::create_directories(this->home());
            (void)std::filesystem::create_directories(this->root());
            return {"fedora", this->state(), this->home(), this->root(), "gnome", "test-host"};
        };

        _nodiscard inline xdump::workspace::Workspace workspace(void) {return xdump::workspace::Workspace(this->host, this->system(), this->profile());};
};

} // namespace end
#endif /* XDUMP_MACHINE_H */
