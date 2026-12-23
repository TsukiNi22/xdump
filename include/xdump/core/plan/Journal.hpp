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
##  @file Journal.hpp

File Description:
##  Journal of what xdump changed, so a revert undoes that and nothing else
\**************************************************************/
#ifndef XDUMP_JOURNAL_H
    #define XDUMP_JOURNAL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <cstddef>                   // std::size_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xdump::plan { // namespace start
//----------------------------------------------------------------//
/* CLASS */

// <file>: {"modules": {"<name>": [<record>, ...]}}, the records in the order they were done.
// Saved after every change: an interrupted apply can still be reverted
class Journal {
    private:
        std::filesystem::path _file;
        x::app::Value _modules = x::app::Value::object();

        // ---------- Pre-Function -------- //
        void save_(void) const;

    public:
        // ---------- Pre-Function -------- //
        void load(void); // no file: empty. Throws Parser: a broken journal is never overwritten
        void append(std::string_view module, const x::app::Value& record); // throws Write
        void remove(std::string_view module, const std::size_t index);     // throws Write
        // The records of the module holding every field of `like` become unfinished, or finished. throws Write
        void mark(std::string_view module, const x::app::Value& like, const bool unfinished);
        _nodiscard bool unfinished(std::string_view module) const;         // a step left one of them half done
        _nodiscard x::app::Value records(std::string_view module) const;    // a list, maybe empty
        _nodiscard std::vector<std::string> modules(void) const;           // the ones with records

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool applied(std::string_view module) const {return !this->records(module).empty();};

        // ---------- Constructor --------- //
        explicit Journal(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

} // namespace end
#endif /* XDUMP_JOURNAL_H */
