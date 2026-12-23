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
##  @file texts.hpp

File Description:
##  Texts of the window, English and French
\**************************************************************/
#ifndef XDUMP_TEXTS_H
    #define XDUMP_TEXTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include <x/design/Texts.hpp>  // x::design::Texts, x::design::Language

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard x::design::Texts make_texts(const x::design::Language language);

} // namespace end

#endif /* XDUMP_TEXTS_H */
