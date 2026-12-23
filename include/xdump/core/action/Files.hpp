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
##  @file Files.hpp

File Description:
##  Files of the profile put in place, after a backup of what was there
\**************************************************************/
#ifndef XDUMP_FILES_H
    #define XDUMP_FILES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IAction.hpp"      // xdump::action::IAction
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xdump::action { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

// One file (or one link) a module puts in place
struct Placement {
    std::filesystem::path source; // in the profile
    std::filesystem::path target; // on the system
    std::string declared;         // target as written in the module, ex: "~/.zshrc"
    bool link = false;
    bool root = false;
};

//----------------------------------------------------------------//
/* CLASS */

class Files final: public xdump::action::IAction {
    public:
        // ---------- Pre-Function -------- //
        void check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const override;
        void plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const override;
        void revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
            const std::size_t index, xdump::plan::Plan& plan) const override;

        // ------------ Function ---------- //
        _nodiscard std::string_view kind(void) const override {return "file";};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Every file the module places, folders expanded. A missing source is named in `missing`
_nodiscard std::vector<xdump::action::Placement> placements(const xdump::plan::Context& context, const xdump::profile::Module& module,
    std::vector<std::string>* missing = nullptr);

// "" when nothing is there, "link:<destination>", "folder", else the digest of the content
_nodiscard std::string file_mark(const std::filesystem::path& path);

} // namespace end
#endif /* XDUMP_FILES_H */
