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
##  @file Menu.hpp

File Description:
##  Menu of the terminal: the modules, their state and what to do with them
\**************************************************************/
#ifndef XDUMP_MENU_H
    #define XDUMP_MENU_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../core/workspace/Workspace.hpp" // xdump::workspace::Workspace
    #include <x/term/tui/widget/Dialog.hpp>       // x::term::Dialog
    #include <x/term/tui/widget/frame.hpp>        // x::term::Border
    #include <x/term/tui/theme/Theme.hpp>         // x::term::Theme
    #include <x/term/tui/widget/List.hpp>         // x::term::List
    #include <optional>                           // std::optional
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <set>                                // std::set

namespace xdump::tty { // namespace start
//----------------------------------------------------------------//
/* ENUM */

// What the program has to do once the menu is left
enum class Action {
    None, // stays in the menu
    Quit,
    Apply,
    Revert,
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The state and the drawing of the menu, without the terminal. Apply and revert leave the menu: they run
 * on the normal screen, with their questions and their output
*/
class Menu {
    private:
        xdump::workspace::Workspace& _workspace;
        x::term::Border _border;
        std::vector<xdump::plan::ModuleStatus> _modules;
        std::set<std::string> _checked;
        x::term::List _list;
        std::optional<x::term::Dialog> _dialog;
        bool _trusting = false; // the dialog asks the approval of the profile
        std::string _message;

        // ---------- Pre-Function -------- //
        void answer_(const x::term::Event& event);
        void showPlan_(void);
        void showTrust_(void);
        void drawDetails_(x::term::Grid& grid, const x::term::Rect& area, const x::term::Theme& theme) const;

    public:
        // ---------- Pre-Function -------- //
        void refresh(void); // the state of the modules asked again
        _nodiscard xdump::tty::Action handle(const x::term::Event& event);
        std::optional<x::term::Point> draw(x::term::Grid& grid, const x::term::Theme& theme);
        _nodiscard std::vector<std::string> chosen(void) const; // the checked modules, else the selected one

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool asking(void) const {return this->_dialog.has_value();};

        // ---------- Constructor --------- //
        explicit Menu(xdump::workspace::Workspace& workspace, const x::term::Border border = x::term::Border::Rounded);
};

} // namespace end
#endif /* XDUMP_MENU_H */
