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
##  @file dialogs.hpp

File Description:
##  Question of the window on a text to read first: a plan, what a profile runs, the files of a sync
\**************************************************************/
#ifndef XDUMP_DIALOGS_H
    #define XDUMP_DIALOGS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include <x/design/Texts.hpp>  // x::design::Texts
    #include <QString>             // QString
    #include <QWidget>             // QWidget

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

struct Review {
    QString title;
    QString intro;
    QString text;        // shown in a fixed width font, not editable
    QString accept;      // label of the button
    bool danger = false; // the button is red, Cancel has the focus
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool review_dialog(QWidget* parent, const x::design::Texts& texts, const xdump::gui::Review& review);

} // namespace end

#endif /* XDUMP_DIALOGS_H */
